#include "csv_reader.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

//去掉字符串两端的空白字符
std::string trim(const std::string& text) {

    size_t first = 0;

    while (first < text.size() &&
           std::isspace(
               static_cast<unsigned char>(text[first]))) {
        ++first;
    }

    size_t last = text.size();

    while (last > first &&
           std::isspace(
               static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }

    return text.substr(first, last - first);
}

} //namespace


std::vector<std::string> parseCsvLine(
    const std::string& line
) {

    std::vector<std::string> fields;
    std::string field;

    bool inQuotes = false;
    bool fieldWasQuoted = false;
    bool quoteClosed = false;

    for (size_t i = 0; i < line.size(); ++i) {

        char ch = line[i];
        //处于引号内部
        if (inQuotes) {

            if (ch == '"') {

                if (i + 1 < line.size() &&
                    line[i + 1] == '"') {

                    field += '"';
                    ++i;

                } else {

                    inQuotes = false;
                    quoteClosed = true;
                }

            } else {

                field += ch;
            }
        //处于引号外部
        } else {

            if (ch == ',') {

                fields.push_back(
                    fieldWasQuoted ? field : trim(field)
                );

                field.clear();
                fieldWasQuoted = false;
                quoteClosed = false;

            } else if (ch == '"') {

                if (!quoteClosed && trim(field).empty()) {

                    field.clear();
                    inQuotes = true;
                    fieldWasQuoted = true;

                } else {

                    throw std::runtime_error(
                        "Unexpected quotation mark"
                    );
                }

            } else {

                if (quoteClosed) {

                    if (!std::isspace(
                        static_cast<unsigned char>(ch))) {

                        throw std::runtime_error(
                            "Unexpected character after quote"
                        );
                    }

                } else {

                    field += ch;
                }
            }
        }
    }

    if (inQuotes) {

        throw std::runtime_error(
            "Unclosed quotation mark"
        );
    }

    fields.push_back(
        fieldWasQuoted ? field : trim(field)
    );

    return fields;
}


//读取 CSV 文件并检查表头
std::vector<CsvRow> readCsv(
    const std::filesystem::path& filePath,
    const std::vector<std::string>& expectedHeader
) {

    std::ifstream fin(filePath, std::ios::binary);

    if (!fin.is_open()) {

        throw std::runtime_error(
            "Cannot open file: " + filePath.u8string()
        );
    }

    std::string line;

    if (!std::getline(fin, line)) {

        throw std::runtime_error(
            "Empty CSV file: " + filePath.u8string()
        );
    }

    // 处理 UTF-8 BOM
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {

        line.erase(0, 3);
    }

    std::vector<std::string> actualHeader =
        parseCsvLine(line);

    if (actualHeader != expectedHeader) {

        throw std::runtime_error(
            "CSV header mismatch: " + filePath.u8string()
        );
    }

    std::vector<CsvRow> rows;

    size_t lineNumber = 1;

    while (std::getline(fin, line)) {

        ++lineNumber;

        if (trim(line).empty()) {
            continue;
        }

        CsvRow row;

        try {

            row = parseCsvLine(line);

        } catch (const std::exception& e) {

            throw std::runtime_error(
                filePath.u8string() + ":" +
                std::to_string(lineNumber) +
                ": " + e.what()
            );
        }

        if (row.size() != expectedHeader.size()) {

            throw std::runtime_error(
                filePath.u8string() + ":" +
                std::to_string(lineNumber) +
                ": incorrect field count"
            );
        }

        rows.push_back(std::move(row));
    }

    return rows;
}


std::vector<CsvRow> readCsv(
    const std::string& filePath,
    const std::vector<std::string>& expectedHeader
) {
    return readCsv(
        std::filesystem::u8path(filePath),
        expectedHeader
    );
}
