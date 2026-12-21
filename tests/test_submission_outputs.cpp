#include "data_loader.h"
#include "validator.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int checkCount = 0;

void expect(bool condition, const std::string& message) {
    ++checkCount;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

std::string readAll(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error(
            "Cannot open output file: " + path.string()
        );
    }

    std::ostringstream content;
    content << input.rdbuf();
    return content.str();
}

Schedule parseStrictSchedule(const std::string& content) {
    const std::string header = "course_id,slot_id,room_id\n";
    std::string normalized = content;

    if (normalized.find("\r\n") != std::string::npos) {
        for (std::size_t i = 0; i < normalized.size(); ++i) {
            if (normalized[i] == '\r') {
                expect(
                    i + 1 < normalized.size() && normalized[i + 1] == '\n',
                    "output contains a lone CR character"
                );
            } else if (normalized[i] == '\n') {
                expect(
                    i > 0 && normalized[i - 1] == '\r',
                    "output mixes LF and CRLF line endings"
                );
            }
        }
        normalized.erase(
            std::remove(normalized.begin(), normalized.end(), '\r'),
            normalized.end()
        );
    } else {
        expect(
            normalized.find('\r') == std::string::npos,
            "output contains a lone CR character"
        );
    }

    expect(
        normalized.rfind(header, 0) == 0,
        "output must start with the exact header line"
    );
    expect(
        !normalized.empty() && normalized.back() == '\n',
        "output must end with a newline"
    );

    Schedule schedule;
    std::size_t start = header.size();

    while (start < normalized.size()) {
        const std::size_t end = normalized.find('\n', start);
        expect(end != std::string::npos, "output line is not terminated");

        const std::string line = normalized.substr(start, end - start);
        expect(!line.empty(), "output contains a blank data line");
        expect(
            line.find('"') == std::string::npos,
            "submission IDs must not require CSV quoting"
        );

        const std::size_t firstComma = line.find(',');
        const std::size_t secondComma =
            firstComma == std::string::npos
                ? std::string::npos
                : line.find(',', firstComma + 1);

        expect(
            firstComma != std::string::npos &&
                secondComma != std::string::npos &&
                line.find(',', secondComma + 1) == std::string::npos,
            "each output row must contain exactly three columns"
        );

        const std::string courseId = line.substr(0, firstComma);
        const std::string slotId = line.substr(
            firstComma + 1,
            secondComma - firstComma - 1
        );
        const std::string roomId = line.substr(secondComma + 1);

        expect(
            !courseId.empty() && !slotId.empty() && !roomId.empty(),
            "output columns must not be empty"
        );

        schedule.push_back({courseId, slotId, roomId});
        start = end + 1;
    }

    return schedule;
}

void verifyGroup(const fs::path& repositoryRoot, const std::string& group) {
    const fs::path inputDirectory = repositoryRoot / "data" / group;
    const fs::path outputFile =
        repositoryRoot / "output" / group / "schedule.csv";

    DataSet data;
    std::string error;
    expect(
        loadData(inputDirectory, data, error),
        group + ": cannot load input data: " + error
    );

    const Schedule schedule = parseStrictSchedule(readAll(outputFile));
    expect(
        schedule.size() == data.courses.size(),
        group + ": schedule row count does not match courses.csv"
    );

    std::vector<std::string> expectedOrder;
    expectedOrder.reserve(data.courses.size());
    for (const Course& course : data.courses) {
        expectedOrder.push_back(course.id);
    }
    std::sort(expectedOrder.begin(), expectedOrder.end());

    for (std::size_t i = 0; i < schedule.size(); ++i) {
        expect(
            schedule[i].courseId == expectedOrder[i],
            group + ": schedule is not sorted by course_id"
        );
    }

    std::string reason;
    expect(
        validateSchedule(data, schedule, reason),
        group + ": independent Validator rejected schedule: " + reason
    );

    std::cout << "[PASS] " << group << ": " << schedule.size()
              << " rows, strict format, sorted order, H1-H7 valid\n";
}

} // namespace

int main(int argc, char* argv[]) {
    const fs::path repositoryRoot =
        argc > 1 ? fs::path(argv[1]) : fs::path(".");

    const std::vector<std::string> groups = {
        "group01",
        "group02",
        "group03",
        "group04",
        "group05",
        "group06"
    };

    int failedGroups = 0;

    for (const std::string& group : groups) {
        try {
            verifyGroup(repositoryRoot, group);
        } catch (const std::exception& exception) {
            ++failedGroups;
            std::cerr << "[FAIL] " << group << ": "
                      << exception.what() << '\n';
        }
    }

    std::cout << "Submission output checks: " << checkCount
              << ", failed groups: " << failedGroups << '\n';

    return failedGroups == 0 ? 0 : 1;
}
