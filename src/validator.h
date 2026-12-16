#pragma once

#include <string>

#include "model.h"

// 独立检查完整课表的 H1-H7 硬约束。
// 成功返回 true 且清空 reason；失败返回 false 并在 reason 中说明原因。
bool validateSchedule(
    const DataSet& data,
    const Schedule& schedule,
    std::string& reason
);
