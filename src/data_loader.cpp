#include "data_loader.h"

#include <charconv>
#include <cctype>
#include <exception>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#include "csv_reader.h"

namespace {

bool isBlank(const std::string& text) {
    for (const char ch : text) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

bool parsePositiveInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    int parsed = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto result = std::from_chars(begin, end, parsed);

    if (result.ec != std::errc{} ||
        result.ptr != end ||
        parsed <= 0) {
        return false;
    }

    value = parsed;
    return true;
}

bool fail(std::string& error, const std::string& message) {
    error = message;
    return false;
}

std::string rowError(
    const std::string& fileName,
    std::size_t dataRowIndex,
    const std::string& message
) {
    return fileName + " data row " +
           std::to_string(dataRowIndex + 1) + ": " + message;
}

} // namespace

bool loadData(
    const std::filesystem::path& inputDirectory,
    DataSet& data,
    std::string& error
) {
    error.clear();

    std::error_code directoryError;
    if (!std::filesystem::is_directory(inputDirectory, directoryError)) {
        if (directoryError) {
            return fail(
                error,
                "Cannot read input directory '" +
                    inputDirectory.string() + "': " +
                    directoryError.message()
            );
        }
        return fail(
            error,
            "Input directory does not exist or is not a directory: '" +
                inputDirectory.string() + "'"
        );
    }

    std::vector<CsvRow> classRows;
    std::vector<CsvRow> roomRows;
    std::vector<CsvRow> slotRows;
    std::vector<CsvRow> courseRows;
    std::vector<CsvRow> availabilityRows;

    try {
        classRows = readCsv(
            inputDirectory / "classes.csv",
            {"class_id", "students"}
        );
        roomRows = readCsv(
            inputDirectory / "rooms.csv",
            {"room_id", "capacity"}
        );
        slotRows = readCsv(
            inputDirectory / "slots.csv",
            {"slot_id"}
        );
        courseRows = readCsv(
            inputDirectory / "courses.csv",
            {"course_id", "course_name", "teacher_id", "class_id"}
        );
        availabilityRows = readCsv(
            inputDirectory / "teacher_availability.csv",
            {"teacher_id", "slot_id"}
        );
    } catch (const std::exception& exception) {
        return fail(error, exception.what());
    }

    if (classRows.empty()) {
        return fail(error, "classes.csv contains no data rows");
    }
    if (roomRows.empty()) {
        return fail(error, "rooms.csv contains no data rows");
    }
    if (slotRows.empty()) {
        return fail(error, "slots.csv contains no data rows");
    }
    if (courseRows.empty()) {
        return fail(error, "courses.csv contains no data rows");
    }

    DataSet loaded;
    loaded.classes.reserve(classRows.size());
    loaded.rooms.reserve(roomRows.size());
    loaded.slots.reserve(slotRows.size());
    loaded.courses.reserve(courseRows.size());

    for (std::size_t i = 0; i < classRows.size(); ++i) {
        const CsvRow& row = classRows[i];
        const std::string& classId = row[0];

        if (isBlank(classId)) {
            return fail(
                error,
                rowError("classes.csv", i, "class_id must not be empty")
            );
        }

        if (loaded.classIndex.count(classId) != 0) {
            return fail(
                error,
                rowError(
                    "classes.csv",
                    i,
                    "duplicate class_id '" + classId + "'"
                )
            );
        }

        int students = 0;
        if (!parsePositiveInt(row[1], students)) {
            return fail(
                error,
                rowError(
                    "classes.csv",
                    i,
                    "students must be a positive integer, got '" +
                        row[1] + "'"
                )
            );
        }

        loaded.classIndex.emplace(classId, loaded.classes.size());
        loaded.classes.push_back({classId, students});
    }

    for (std::size_t i = 0; i < roomRows.size(); ++i) {
        const CsvRow& row = roomRows[i];
        const std::string& roomId = row[0];

        if (isBlank(roomId)) {
            return fail(
                error,
                rowError("rooms.csv", i, "room_id must not be empty")
            );
        }

        if (loaded.roomIndex.count(roomId) != 0) {
            return fail(
                error,
                rowError(
                    "rooms.csv",
                    i,
                    "duplicate room_id '" + roomId + "'"
                )
            );
        }

        int capacity = 0;
        if (!parsePositiveInt(row[1], capacity)) {
            return fail(
                error,
                rowError(
                    "rooms.csv",
                    i,
                    "capacity must be a positive integer, got '" +
                        row[1] + "'"
                )
            );
        }

        loaded.roomIndex.emplace(roomId, loaded.rooms.size());
        loaded.rooms.push_back({roomId, capacity});
    }

    for (std::size_t i = 0; i < slotRows.size(); ++i) {
        const std::string& slotId = slotRows[i][0];

        if (isBlank(slotId)) {
            return fail(
                error,
                rowError("slots.csv", i, "slot_id must not be empty")
            );
        }

        if (loaded.slotSet.count(slotId) != 0) {
            return fail(
                error,
                rowError(
                    "slots.csv",
                    i,
                    "duplicate slot_id '" + slotId + "'"
                )
            );
        }

        loaded.slotSet.insert(slotId);
        loaded.slots.push_back(slotId);
    }

    for (std::size_t i = 0; i < courseRows.size(); ++i) {
        const CsvRow& row = courseRows[i];
        const std::string& courseId = row[0];
        const std::string& courseName = row[1];
        const std::string& teacherId = row[2];
        const std::string& classId = row[3];

        if (isBlank(courseId)) {
            return fail(
                error,
                rowError("courses.csv", i, "course_id must not be empty")
            );
        }
        if (isBlank(courseName)) {
            return fail(
                error,
                rowError("courses.csv", i, "course_name must not be empty")
            );
        }
        if (isBlank(teacherId)) {
            return fail(
                error,
                rowError("courses.csv", i, "teacher_id must not be empty")
            );
        }
        if (isBlank(classId)) {
            return fail(
                error,
                rowError("courses.csv", i, "class_id must not be empty")
            );
        }

        if (loaded.courseIndex.count(courseId) != 0) {
            return fail(
                error,
                rowError(
                    "courses.csv",
                    i,
                    "duplicate course_id '" + courseId + "'"
                )
            );
        }

        if (loaded.classIndex.count(classId) == 0) {
            return fail(
                error,
                rowError(
                    "courses.csv",
                    i,
                    "unknown class_id '" + classId + "'"
                )
            );
        }

        const std::size_t courseIndex = loaded.courses.size();
        loaded.courseIndex.emplace(courseId, courseIndex);
        loaded.courses.push_back(
            {courseId, courseName, teacherId, classId}
        );
        loaded.teacherIds.insert(teacherId);
        loaded.coursesByTeacher[teacherId].push_back(courseIndex);
        loaded.coursesByClass[classId].push_back(courseIndex);
    }

    // 即使某位教师没有任何可用时段，也保留一个空集合。
    // 这种情况属于“数学上可能无解”，不是 CSV 格式错误。
    for (const std::string& teacherId : loaded.teacherIds) {
        loaded.teacherAvailability[teacherId];
    }

    std::set<std::pair<std::string, std::string>> seenAvailability;

    for (std::size_t i = 0; i < availabilityRows.size(); ++i) {
        const CsvRow& row = availabilityRows[i];
        const std::string& teacherId = row[0];
        const std::string& slotId = row[1];

        if (isBlank(teacherId)) {
            return fail(
                error,
                rowError(
                    "teacher_availability.csv",
                    i,
                    "teacher_id must not be empty"
                )
            );
        }
        if (isBlank(slotId)) {
            return fail(
                error,
                rowError(
                    "teacher_availability.csv",
                    i,
                    "slot_id must not be empty"
                )
            );
        }

        if (loaded.teacherIds.count(teacherId) == 0) {
            return fail(
                error,
                rowError(
                    "teacher_availability.csv",
                    i,
                    "teacher_id '" + teacherId +
                        "' does not appear in courses.csv"
                )
            );
        }

        if (loaded.slotSet.count(slotId) == 0) {
            return fail(
                error,
                rowError(
                    "teacher_availability.csv",
                    i,
                    "unknown slot_id '" + slotId + "'"
                )
            );
        }

        if (!seenAvailability.emplace(teacherId, slotId).second) {
            return fail(
                error,
                rowError(
                    "teacher_availability.csv",
                    i,
                    "duplicate teacher availability '" + teacherId +
                        "' + '" + slotId + "'"
                )
            );
        }

        loaded.teacherAvailability[teacherId].insert(slotId);
    }

    data = std::move(loaded);
    return true;
}
