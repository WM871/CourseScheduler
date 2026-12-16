#pragma once

#include <filesystem>
#include <string>

#include "model.h"

// 从 inputDirectory 读取五张输入表并建立索引。
// 成功返回 true；失败返回 false 并在 error 中给出可读原因。
bool loadData(
    const std::filesystem::path& inputDirectory,
    DataSet& data,
    std::string& error
);
