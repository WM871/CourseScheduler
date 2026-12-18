#pragma once
#include "model.h"

//一个候选安排
struct Candidate {
    std::string slotId;
    std::string roomId;
};

//单门课程的候选域
using Domain = std::vector<Candidate>;

//所有课程的候选域
using Domains = std::vector<Domain>;

//生成所有课程的初始候选域
Domains generateDomains(const DataSet& data);

//求解完整课程表
bool solve(const DataSet& data, Schedule& result);
