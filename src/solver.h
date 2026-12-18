#pragma once
#include "model.h"
#include <cstddef>
#include <string>
#include <vector>


//一个候选安排：时间段 + 教室
struct Candidate {
    std::string slotId;
    std::string roomId;
};

//一门课程的候选域
using Domain = std::vector<Candidate>;

//所有课程的候选域
using Domains = std::vector<Domain>;

//搜索策略
enum class SearchMode {
    Baseline,
    MRV,
    MRVForwardChecking
};

//搜索过程统计
struct SolverStats {
    std::size_t dfsCalls = 0;
    std::size_t candidateChecks = 0;
    std::size_t assignmentsTried = 0;
    std::size_t backtracks = 0;
    std::size_t forwardPrunes = 0;
};

//生成初始候选域
Domains generateDomains(const DataSet& data);

//保留原来的公共接口
bool solve(
    const DataSet& data,
    Schedule& result
);

bool solve(
    const DataSet& data,
    Schedule& result,
    SearchMode mode,
    SolverStats& stats
);
