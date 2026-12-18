#include "solver.h"
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>


DataSet makeData() {
    DataSet data;

    data.classes = {
        {"G1", 20},
        {"G2", 40},
        {"G3", 20}
    };

    data.classIndex = {
        {"G1", 0},
        {"G2", 1},
        {"G3", 2}
    };

    data.rooms = {
        {"R1", 50},
        {"R2", 20}
    };

    data.slots = {"T1", "T2"};

    data.teacherAvailability = {
        {"P1", {"T1", "T2"}},
        {"P2", {"T1"}},
        {"P3", {"T1", "T2"}}
    };

    data.courses = {
        {"A", "A", "P1", "G1"},
        {"B", "B", "P2", "G2"},
        {"C", "C", "P3", "G3"}
    };

    return data;
}


//测试专用合法性检查
bool checkResult(const DataSet& data,const Schedule& result) {
    if (result.size() != data.courses.size()) {
        return false;
    }

    std::unordered_map<std::string, const Course*> courses;
    std::unordered_map<std::string, int> capacities;

    std::unordered_set<std::string> slots(
        data.slots.begin(),
        data.slots.end()
    );

    for (const Course& course : data.courses) {
        courses.emplace(course.id, &course);
    }

    for (const Room& room : data.rooms) {
        capacities.emplace(room.id, room.capacity);
    }

    std::unordered_set<std::string> seenCourses;

    std::unordered_map<std::string, std::unordered_set<std::string>> teachers, classes, rooms;

    for (const Assignment& a : result) {
        if (!courses.count(a.courseId) ||
            !capacities.count(a.roomId) ||
            !slots.count(a.slotId)) {
            return false;
        }

        if (!seenCourses.insert(a.courseId).second) {
            return false;
        }

        const Course& course = *courses.at(a.courseId);

        const ClassInfo& group = data.classes.at(
            data.classIndex.at(course.classId)
        );

        if (capacities.at(a.roomId) < group.students) {
            return false;
        }

        auto available = data.teacherAvailability.find(course.teacherId);

        if (available == data.teacherAvailability.end() ||
            !available->second.count(a.slotId)) {
            return false;
        }

        if (!teachers[a.slotId].insert(course.teacherId).second ||
            !classes[a.slotId].insert(course.classId).second ||
            !rooms[a.slotId].insert(a.roomId).second) {
            return false;
        }
    }

    return true;
}


void printStats(
    const std::string& name,
    const SolverStats& stats
) {
    std::cout << "\n" << name << "\n";

    std::cout << "DFS calls: " << stats.dfsCalls << "\n";

    std::cout << "Candidate checks: " << stats.candidateChecks << "\n";

    std::cout << "Assignments tried: " << stats.assignmentsTried << "\n";

    std::cout << "Backtracks: " << stats.backtracks << "\n";

    std::cout << "Forward prunes: " << stats.forwardPrunes << "\n";
}


int main() {
    const SearchMode modes[] = {
        SearchMode::Baseline,
        SearchMode::MRV,
        SearchMode::MRVForwardChecking
    };

    const std::string names[] = {
        "Baseline DFS",
        "MRV",
        "MRV + Forward Checking"
    };


    //Test 1: 三种算法都应找到合法解
    DataSet data = makeData();

    for (int i = 0; i < 3; ++i) {

        Schedule result;
        SolverStats stats;

        bool found = solve(
            data, result, modes[i], stats
        );

        assert(found);
        assert(checkResult(data, result));

        printStats(names[i], stats);
    }

    std::cout << "\nPASS 1: all modes find valid schedules\n";


    //Test 2: 合法输入，但整体无解
    DataSet impossible = makeData();

    impossible.slots = {"T1"};

    impossible.teacherAvailability = {
        {"P1", {"T1"}},
        {"P2", {"T1"}},
        {"P3", {"T1"}}
    };

    //三门课、一个时段、两间教室
    //每门课都有初始候选，但整体无法安排

    for (int i = 0; i < 3; ++i) {

        Schedule result;
        SolverStats stats;

        bool found = solve(
            impossible, result, modes[i], stats
        );

        assert(!found);
        assert(result.empty());

        if (modes[i] == SearchMode::MRVForwardChecking) {
            assert(stats.forwardPrunes > 0);
        }

        printStats(names[i], stats);
    }

    std::cout << "\nPASS 2: all modes detect no solution\n";


    //Test 3: 初始候选域为空
    DataSet emptyDomain = makeData();

    emptyDomain.classes[1].students = 100;

    Schedule result;
    SolverStats stats;

    assert(!solve(
        emptyDomain,
        result,
        SearchMode::MRVForwardChecking,
        stats
    ));

    assert(result.empty());
    assert(stats.dfsCalls == 0);

    std::cout << "PASS 3: empty domain detected\n";


    //Test 4: 连续调用时状态必须重置
    assert(solve(
        data,
        result,
        SearchMode::MRVForwardChecking,
        stats
    ));

    assert(checkResult(data, result));

    assert(!solve(
        impossible,
        result,
        SearchMode::MRVForwardChecking,
        stats
    ));

    assert(result.empty());

    assert(solve(
        data,
        result,
        SearchMode::MRVForwardChecking,
        stats
    ));

    assert(checkResult(data, result));

    std::cout << "PASS 4: repeated calls\n";


    //Test 5: 保留原公共接口
    assert(solve(data, result));
    assert(checkResult(data, result));

    std::cout << "PASS 5: default solve interface\n";

    std::cout << "\nAll optimized solver tests passed.\n";

    return 0;
}
