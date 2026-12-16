#pragma once

#include <filesystem>
#include <string>

#include "model.h"

// solved == true：写表头并按 course_id 排序写每项安排。
// solved == false：文件严格只写一行 NO SOLUTION。
// 成功返回 true；失败返回 false 并在 error 中说明原因。
bool writeSchedule(
    const std::filesystem::path& outputFile,
    bool solved,
    const Schedule& schedule,
    std::string& error
);
