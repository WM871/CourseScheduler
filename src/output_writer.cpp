#include "output_writer.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace {

bool fail(std::string& error, const std::string& message) {
    error = message;
    return false;
}

std::string escapeCsvField(const std::string& field) {
    const bool needsQuotes =
        field.find(',') != std::string::npos ||
        field.find('"') != std::string::npos ||
        field.find('\r') != std::string::npos ||
        field.find('\n') != std::string::npos;

    if (!needsQuotes) {
        return field;
    }

    std::string escaped;
    escaped.reserve(field.size() + 2);
    escaped.push_back('"');
    for (const char ch : field) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

bool finishStream(
    std::ofstream& output,
    const std::filesystem::path& outputFile,
    std::string& error
) {
    output.flush();
    if (!output.good()) {
        return fail(
            error,
            "Failed while writing output file: '" +
                outputFile.string() + "'"
        );
    }

    output.close();
    if (output.fail()) {
        return fail(
            error,
            "Failed while closing output file: '" +
                outputFile.string() + "'"
        );
    }

    return true;
}

} // namespace

bool writeSchedule(
    const std::filesystem::path& outputFile,
    bool solved,
    const Schedule& schedule,
    std::string& error
) {
    error.clear();

    if (outputFile.empty()) {
        return fail(error, "Output file path must not be empty");
    }

    const std::filesystem::path parent = outputFile.parent_path();
    if (!parent.empty()) {
        std::error_code directoryError;
        std::filesystem::create_directories(parent, directoryError);
        if (directoryError) {
            return fail(
                error,
                "Cannot create output directory '" + parent.string() +
                    "': " + directoryError.message()
            );
        }
    }

    std::ofstream output(
        outputFile,
        std::ios::binary | std::ios::trunc
    );
    if (!output.is_open()) {
        return fail(
            error,
            "Cannot open output file for writing: '" +
                outputFile.string() + "'"
        );
    }

    if (!solved) {
        output << "NO SOLUTION\n";
        return finishStream(output, outputFile, error);
    }

    output << "course_id,slot_id,room_id\n";

    Schedule ordered = schedule;
    std::sort(
        ordered.begin(),
        ordered.end(),
        [](const Assignment& left, const Assignment& right) {
            if (left.courseId != right.courseId) {
                return left.courseId < right.courseId;
            }
            if (left.slotId != right.slotId) {
                return left.slotId < right.slotId;
            }
            return left.roomId < right.roomId;
        }
    );

    for (const Assignment& assignment : ordered) {
        output << escapeCsvField(assignment.courseId) << ','
               << escapeCsvField(assignment.slotId) << ','
               << escapeCsvField(assignment.roomId) << '\n';
    }

    return finishStream(output, outputFile, error);
}
