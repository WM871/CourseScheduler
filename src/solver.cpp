#include "solver.h"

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


//DFS 与资源占用状态
namespace {
struct SlotUsage {
    std::unordered_set<std::string> teachers;
    std::unordered_set<std::string> classes;
    std::unordered_set<std::string> rooms;
};

using Usage =
    std::unordered_map<std::string, SlotUsage>;

// 检查候选位置是否发生冲突
bool canAssign(const Course& course, const Candidate& candidate, const SlotUsage& used) {
    return
        used.teachers.count(course.teacherId) == 0 &&
        used.classes.count(course.classId) == 0 &&
        used.rooms.count(candidate.roomId) == 0;
}

//DFS 回溯搜索
bool dfs(
    std::size_t index,
    const DataSet& data,
    const Domains& domains,
    Usage& usage,
    Schedule& result) {
    //递归终止条件
    if (index == data.courses.size()) {
        return true;
    }

    //获取当前课程
    const Course& course = data.courses[index];

    //遍历当前课程的所有候选位置
    for (const Candidate& candidate : domains[index]) {
        SlotUsage& used = usage.at(candidate.slotId);

        //检查三类资源冲突
        if (!canAssign(course, candidate, used)) {
            continue;
        }

        //做出选择
        used.teachers.insert(course.teacherId);
        used.classes.insert(course.classId);
        used.rooms.insert(candidate.roomId);

        result.push_back({course.id, candidate.slotId, candidate.roomId});

        //递归安排下一门课
        if (dfs(index + 1, data, domains, usage, result)) {
            return true;
        }

        //回溯
        result.pop_back();

        used.rooms.erase(candidate.roomId);
        used.classes.erase(course.classId);
        used.teachers.erase(course.teacherId);
    }

    //当前分支无法得到完整解
    return false;
}

}

//对外提供的求解器入口
bool solve(const DataSet& data, Schedule& result) {
    result.clear();

    const Domains domains = generateDomains(data);

    //如果有课程完全没有候选位置，直接判定无解
    for (const Domain& domain : domains) {
        if (domain.empty()) {
            return false;
        }
    }

    //初始化每个时间段的资源占用状态
    Usage usage;

    for (const auto& slot : data.slots) {
        usage.emplace(slot, SlotUsage{});
    }

    //从第一门课程开始
    return dfs(0, data, domains, usage, result);
}
