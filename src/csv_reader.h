#pragma once
#include <string>
#include <vector>

using CsvRow = std::vector<std::string>;

std::vector<std::string> parseCsvLine(const std::string& line);

std::vector<CsvRow> readCsv(
    const std::string& filePath,
    const std::vector<std::string>& expectedHeader
);
