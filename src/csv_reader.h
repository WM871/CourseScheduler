#pragma once
#include <filesystem>
#include <string>
#include <vector>

using CsvRow = std::vector<std::string>;

std::vector<std::string> parseCsvLine(const std::string& line);

std::vector<CsvRow> readCsv(
    const std::string& filePath,
    const std::vector<std::string>& expectedHeader
);

// 使用文件系统路径读取，确保 Windows 下包含非 ASCII 字符的路径可用。
std::vector<CsvRow> readCsv(
    const std::filesystem::path& filePath,
    const std::vector<std::string>& expectedHeader
);
