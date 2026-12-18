#include "solver.h"
#include <algorithm>
#include <limits>
#include <unordered_map>
#include <unordered_set>


//生成初始候选域
Domains generateDomains(const DataSet& data) {
    Domains domains(data.courses.size());
    for (std::size_t i = 0; i < data.courses.size(); ++i) {
        const Course& course = data.courses[i];

        const ClassInfo& group = data.classes.at(
            data.classIndex.at(course.classId)
        );

        auto available = data.teacherAvailability.find(course.teacherId);

        if (available == data.teacherAvailability.end()) {
            continue;
        }

        for (const auto& slot : data.slots) {
            if (available->second.count(slot) == 0) {
                continue;
            }
            for (const Room& room : data.rooms) {
                if (room.capacity >= group.students) {
                    domains[i].push_back({
                        slot,
                        room.id
                    });
                }
            }
        }
    }

    return domains;
}


//内部搜索状态
namespace {
struct SlotUsage {
    std::unordered_set<std::string> teachers;
    std::unordered_set<std::string> classes;
    std::unordered_set<std::string> rooms;
};

using Usage = std::unordered_map<std::string, SlotUsage>;


//冲突检查
bool canAssign(
    const Course& course,
    const Candidate& candidate,
    const SlotUsage& used,
    SolverStats& stats
) {
    ++stats.candidateChecks;

    return
        used.teachers.count(course.teacherId) == 0 &&
        used.classes.count(course.classId) == 0 &&
        used.rooms.count(candidate.roomId) == 0;
}


//计算当前合法候选数量
std::size_t countLegalCandidates(
    std::size_t courseIndex,
    const DataSet& data,
    const Domains& domains,
    const Usage& usage,
    SolverStats& stats
) {

    const Course& course = data.courses[courseIndex];
    std::size_t count = 0;

    for (const Candidate& candidate : domains[courseIndex]) {
        const SlotUsage& used = usage.at(candidate.slotId);
        if (canAssign(course, candidate, used, stats)) {
            ++count;
        }
    }

    return count;
}


//选择下一门课程
std::size_t selectCourse(
    const DataSet& data,
    const Domains& domains,
    const Usage& usage,
    const std::vector<bool>& assigned,
    SearchMode mode,
    SolverStats& stats
) {
    const std::size_t n = data.courses.size();
    std::size_t bestIndex = n;

    std::size_t minCount = std::numeric_limits<std::size_t>::max();

    for (std::size_t i = 0; i < n; ++i) {
        //已安排的课程不再考虑
        if (assigned[i]) {
            continue;
        }
        //基础 DFS：选择第一门未安排课程
        if (mode == SearchMode::Baseline) {
            return i;
        }

        //MRV：计算当前合法候选数量
        std::size_t count = countLegalCandidates(i,data,domains,usage,stats);

        if (count < minCount) {
            minCount = count;
            bestIndex = i;
        }

        //0是最小可能值
        if (minCount == 0) {
            break;
        }
    }

    return bestIndex;
}


//前向检查
bool forwardCheck(
    const DataSet& data,
    const Domains& domains,
    const Usage& usage,
    const std::vector<bool>& assigned,
    SolverStats& stats
) {
    for (std::size_t i = 0; i < data.courses.size(); ++i) {
        if (assigned[i]) {
            continue;
        }

        const Course& course = data.courses[i];
        bool hasLegalCandidate = false;

        for (const Candidate& candidate : domains[i]) {
            const SlotUsage& used = usage.at(candidate.slotId);
            if (canAssign(course, candidate, used, stats)) {
                hasLegalCandidate = true;
                break;
            }
        }

        //某门未安排课程没有任何合法位置
        if (!hasLegalCandidate) {
            return false;
        }
    }

    return true;
}


//DFS 回溯搜索
bool dfs(
    std::size_t assignedCount,
    const DataSet& data,
    const Domains& domains,
    Usage& usage,
    std::vector<bool>& assigned,
    Schedule& result,
    SearchMode mode,
    SolverStats& stats
) {
    ++stats.dfsCalls;

    //递归终止条件
    if (assignedCount == data.courses.size()) {
        return true;
    }


    //选择下一门课程
    std::size_t courseIndex = selectCourse(data, domains, usage, assigned, mode, stats);

    if (courseIndex == data.courses.size()) {
        return false;
    }

    const Course& course =
        data.courses[courseIndex];

    //遍历候选位置
    for (const Candidate& candidate : domains[courseIndex]) {
        SlotUsage& used = usage.at(candidate.slotId);

        if (!canAssign(course, candidate, used, stats)) {
            continue;
        }

        //做出选择
        assigned[courseIndex] = true;

        used.teachers.insert(course.teacherId);
        used.classes.insert(course.classId);
        used.rooms.insert(candidate.roomId);

        result.push_back({
            course.id,
            candidate.slotId,
            candidate.roomId
        });

        ++stats.assignmentsTried;

        //前向检查
        bool feasible = true;

        if (mode == SearchMode::MRVForwardChecking) {
            feasible = forwardCheck( data, domains, usage, assigned, stats);

            if (!feasible) {
                ++stats.forwardPrunes;
            }
        }

        //递归搜索
        if (feasible &&
            dfs(
                assignedCount + 1,
                data,
                domains,
                usage,
                assigned,
                result,
                mode,
                stats
            )) {

            return true;
        }


        //回溯恢复全部状态
        result.pop_back();

        used.rooms.erase(candidate.roomId);
        used.classes.erase(course.classId);
        used.teachers.erase(course.teacherId);

        assigned[courseIndex] = false;

        ++stats.backtracks;
    }


    //所有候选均无法形成完整解
    return false;
}

} // namespace


//可配置求解器入口
bool solve(const DataSet& data, Schedule& result, SearchMode mode, SolverStats& stats) {
    result.clear();
    stats = SolverStats{};

    const Domains domains = generateDomains(data);

    //初始空域检查
    for (const Domain& domain : domains) {
        if (domain.empty()) {
            return false;
        }
    }

    //初始化资源占用状态
    Usage usage;

    for (const auto& slot : data.slots) {
        usage.emplace(slot, SlotUsage{});
    }


    //初始化课程安排状态
    std::vector<bool> assigned(data.courses.size(),false);

    //开始搜索
    bool found = dfs(
        0,
        data,
        domains,
        usage,
        assigned,
        result,
        mode,
        stats
    );

    //有解时按照课程编号排序
    if (found) {
        std::sort(
            result.begin(),
            result.end(),
            [](const Assignment& a, const Assignment& b) {
                return a.courseId < b.courseId;
            }
        );
    }

    return found;
}


//保留原来的公共接口
bool solve(const DataSet& data,Schedule& result) {
    SolverStats stats;

    return solve(data, result, SearchMode::MRVForwardChecking, stats);
}
