#include <cassert>
#include <iostream>
#include "solver.h"


//构建基础测试数据
DataSet makeData() {
    DataSet data;

    data.classes = {
        {"G1", 20},
        {"G2", 40}
    };

    data.classIndex = {
        {"G1", 0},
        {"G2", 1}
    };

    data.rooms = {
        {"R1", 50},
        {"R2", 20}
    };

    data.slots = {"T1", "T2"};

    data.teacherAvailability = {
        {"P1", {"T1", "T2"}},
        {"P2", {"T1"}}
    };

    return data;
}

int main() {

    Schedule result;

    //Test 1-教室冲突与回溯
    DataSet data = makeData();

    data.courses = {
        {"A", "A", "P1", "G1"},
        {"B", "B", "P2", "G2"}
    };

    assert(solve(data, result));
    assert(result.size() == 2);
    assert(result[0].slotId == "T1" &&
           result[0].roomId == "R2");
    assert(result[1].slotId == "T1" &&
           result[1].roomId == "R1");

    std::cout
        << "PASS 1: room conflict and backtracking\n";

    //Test 2-教师冲突
    data = makeData();

    data.courses = {
        {"A", "A", "P1", "G1"},
        {"B", "B", "P1", "G2"}
    };

    assert(solve(data, result));
    assert(result.size() == 2);
    assert(result[0].slotId != result[1].slotId);

    std::cout
        << "PASS 2: teacher conflict\n";

    //Test 3-班级冲突与状态恢复
    data = makeData();

    data.courses = {
        {"A", "A", "P1", "G1"},
        {"B", "B", "P2", "G1"}
    };

    assert(solve(data, result));
    assert(result.size() == 2);
    assert(result[0].slotId == "T2" &&
           result[1].slotId == "T1");

    std::cout
        << "PASS 3: class conflict and state restoration\n";

    //Test 4-候选域非空，但整个问题无解
    data = makeData();

    data.courses = {
        {"A", "A", "P2", "G1"},
        {"B", "B", "P2", "G2"}
    };

    assert(!solve(data, result));
    assert(result.empty());

    std::cout
        << "PASS 4: unsatisfiable, nonempty domains\n";

    //Test 5-教室容量不足
    data = makeData();

    data.classes[1].students = 100;

    data.courses = {
        {"A", "A", "P1", "G2"}
    };

    assert(!solve(data, result));
    assert(result.empty());

    std::cout
        << "PASS 5: insufficient capacity\n";

    //Test 6-教师没有可用时段
    data = makeData();

    data.courses = {
        {"A", "A", "P3", "G1"}
    };

    assert(!solve(data, result));
    assert(result.empty());

    std::cout
        << "PASS 6: unavailable teacher\n";

    std::cout << "All solver tests passed.\n";
}
