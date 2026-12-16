#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "csv_reader.h"
#include "data_loader.h"
#include "output_writer.h"
#include "validator.h"

namespace fs = std::filesystem;

namespace {

int checkCount = 0;

void expect(bool condition, const std::string& message) {
    ++checkCount;
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void expectThrows(
    Function&& function,
    const std::string& expectedText,
    const std::string& label
) {
    ++checkCount;
    try {
        function();
    } catch (const std::exception& exception) {
        const std::string actual = exception.what();
        expect(
            actual.find(expectedText) != std::string::npos,
            label + ": expected exception containing '" + expectedText +
                "', got '" + actual + "'"
        );
        return;
    }

    throw std::runtime_error(
        label + ": expected exception containing '" + expectedText +
        "', but nothing was thrown"
    );
}

fs::path uniqueTempPath(const std::string& label) {
    static int serial = 0;
    const auto tick = std::chrono::steady_clock::now()
        .time_since_epoch()
        .count();
    ++serial;
    return fs::temp_directory_path() /
           ("coursescheduler_member_b_" + label + "_" +
            std::to_string(tick) + "_" + std::to_string(serial));
}

class TempDir {
public:
    explicit TempDir(const std::string& label)
        : path_(uniqueTempPath(label)) {
        std::error_code error;
        const bool created = fs::create_directories(path_, error);
        if (error || !created) {
            throw std::runtime_error(
                "Cannot create temporary directory '" + path_.string() +
                "': " + error.message()
            );
        }
    }

    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const fs::path& path() const {
        return path_;
    }

private:
    fs::path path_;
};

void writeText(const fs::path& path, const std::string& text) {
    if (!path.parent_path().empty()) {
        std::error_code error;
        fs::create_directories(path.parent_path(), error);
        if (error) {
            throw std::runtime_error(
                "Cannot create test directory: " + error.message()
            );
        }
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open()) {
        throw std::runtime_error(
            "Cannot open test file for writing: " + path.string()
        );
    }
    output << text;
    if (!output.good()) {
        throw std::runtime_error(
            "Cannot write test file: " + path.string()
        );
    }
}

std::string readText(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error(
            "Cannot open test file for reading: " + path.string()
        );
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

void createValidFixture(const fs::path& directory) {
    writeText(
        directory / "classes.csv",
        "class_id,students\n"
        "G1,20\n"
        "G2,30\n"
    );
    writeText(
        directory / "rooms.csv",
        "room_id,capacity\n"
        "R1,20\n"
        "R2,40\n"
    );
    writeText(
        directory / "slots.csv",
        "slot_id\n"
        "T1\n"
        "T2\n"
    );
    writeText(
        directory / "courses.csv",
        "course_id,course_name,teacher_id,class_id\n"
        "C01,Algorithms,P1,G1\n"
        "C02,Math,P2,G2\n"
    );
    writeText(
        directory / "teacher_availability.csv",
        "teacher_id,slot_id\n"
        "P1,T1\n"
        "P2,T1\n"
        "P2,T2\n"
    );
}

void expectLoadFailure(
    const std::string& label,
    const std::string& fileName,
    const std::string& replacementContent,
    const std::string& expectedError
) {
    TempDir temporary("bad_" + label);
    createValidFixture(temporary.path());

    const fs::path target = temporary.path() / fileName;
    if (replacementContent == "__REMOVE__") {
        std::error_code error;
        fs::remove(target, error);
        expect(!error, label + ": failed to remove fixture file");
    } else {
        writeText(target, replacementContent);
    }

    DataSet data;
    std::string error;
    const bool loaded = loadData(temporary.path(), data, error);
    expect(!loaded, label + ": invalid input was accepted");
    expect(
        error.find(expectedError) != std::string::npos,
        label + ": expected error containing '" + expectedError +
            "', got '" + error + "'"
    );
}

DataSet makeValidationData() {
    DataSet data;
    data.classes = {
        {"G1", 20},
        {"G2", 35}
    };
    data.rooms = {
        {"R1", 25},
        {"R2", 40},
        {"R3", 20}
    };
    data.slots = {"T1", "T2", "T3"};
    data.courses = {
        {"C01", "Algorithms", "P1", "G1"},
        {"C02", "Math", "P1", "G2"},
        {"C03", "Programming", "P2", "G1"}
    };
    data.teacherAvailability = {
        {"P1", {"T1", "T2"}},
        {"P2", {"T1", "T2", "T3"}}
    };
    return data;
}

void testCsvReader() {
    TempDir temporary("csv");

    const std::vector<std::string> fields = parseCsvLine(
        " a , \"b,c\" ,,\"x\"\"y\",z "
    );
    expect(
        fields == std::vector<std::string>(
            {"a", "b,c", "", "x\"y", "z"}
        ),
        "parseCsvLine did not parse quoted and empty fields correctly"
    );

    expectThrows(
        [] { parseCsvLine("\"unterminated"); },
        "Unclosed quotation mark",
        "unterminated quote"
    );
    expectThrows(
        [] { parseCsvLine("\"a\"x,b"); },
        "Unexpected character after quote",
        "characters after quote"
    );

    const fs::path validCsv = temporary.path() / "bom_crlf.csv";
    writeText(
        validCsv,
        "\xEF\xBB\xBFid,value\r\n"
        "\r\n"
        " first , 1 \r\n"
        "\"a,b\",\"x\"\"y\"\r\n"
    );
    const std::vector<CsvRow> rows =
        readCsv(validCsv, {"id", "value"});
    expect(rows.size() == 2, "readCsv should skip the blank line");
    expect(rows[0][0] == "first", "readCsv should trim unquoted fields");
    expect(rows[0][1] == "1", "readCsv did not read an unquoted value");
    expect(rows[1][0] == "a,b", "readCsv did not read a quoted comma");
    expect(rows[1][1] == "x\"y", "readCsv did not unescape a quote");

    const fs::path wrongHeader = temporary.path() / "wrong_header.csv";
    writeText(wrongHeader, "name,value\na,1\n");
    expectThrows(
        [&] { readCsv(wrongHeader, {"id", "value"}); },
        "CSV header mismatch",
        "wrong header"
    );

    const fs::path wrongCount = temporary.path() / "wrong_count.csv";
    writeText(wrongCount, "id,value\na\n");
    expectThrows(
        [&] { readCsv(wrongCount, {"id", "value"}); },
        "incorrect field count",
        "wrong field count"
    );

    expectThrows(
        [&] {
            readCsv(
                temporary.path() / "missing.csv",
                {"id"}
            );
        },
        "Cannot open file",
        "missing CSV file"
    );
}

void testLoadValidFixture() {
    TempDir temporary("valid_fixture");
    createValidFixture(temporary.path());

    DataSet data;
    std::string error;
    expect(
        loadData(temporary.path(), data, error),
        "valid fixture failed to load: " + error
    );
    expect(error.empty(), "successful load should clear error");
    expect(data.classes.size() == 2, "unexpected class count");
    expect(data.rooms.size() == 2, "unexpected room count");
    expect(data.slots.size() == 2, "unexpected slot count");
    expect(data.courses.size() == 2, "unexpected course count");
    expect(
        data.courseIndex.at("C01") == 0 &&
            data.courseIndex.at("C02") == 1,
        "courseIndex was not populated"
    );
    expect(
        data.classIndex.at("G2") == 1 &&
            data.roomIndex.at("R2") == 1,
        "class or room index was not populated"
    );
    expect(
        data.slotSet.count("T1") == 1 &&
            data.slotSet.count("T2") == 1,
        "slotSet was not populated"
    );
    expect(data.teacherIds.size() == 2, "teacherIds was not populated");
    expect(
        data.coursesByTeacher.at("P1") ==
            std::vector<std::size_t>({0}),
        "coursesByTeacher was not populated"
    );
    expect(
        data.coursesByClass.at("G2") ==
            std::vector<std::size_t>({1}),
        "coursesByClass was not populated"
    );
    expect(
        data.teacherAvailability.at("P2").count("T2") == 1,
        "teacherAvailability was not populated"
    );
}

void testNoAvailabilityIsValidInput() {
    TempDir temporary("no_availability");
    createValidFixture(temporary.path());
    writeText(
        temporary.path() / "teacher_availability.csv",
        "teacher_id,slot_id\n"
    );

    DataSet data;
    std::string error;
    expect(
        loadData(temporary.path(), data, error),
        "missing availability rows should be a solvable-domain issue, "
        "not a loader error: " + error
    );
    expect(
        data.teacherAvailability.at("P1").empty() &&
            data.teacherAvailability.at("P2").empty(),
        "teachers without availability should retain empty sets"
    );
}

void testLoaderRejectsInvalidInputs() {
    expectLoadFailure(
        "missing_file",
        "courses.csv",
        "__REMOVE__",
        "Cannot open file"
    );
    expectLoadFailure(
        "wrong_header",
        "classes.csv",
        "class_id,people\nG1,20\nG2,30\n",
        "CSV header mismatch"
    );
    expectLoadFailure(
        "empty_classes",
        "classes.csv",
        "class_id,students\n",
        "contains no data rows"
    );
    expectLoadFailure(
        "duplicate_class",
        "classes.csv",
        "class_id,students\nG1,20\nG1,30\n",
        "duplicate class_id 'G1'"
    );
    expectLoadFailure(
        "bad_students",
        "classes.csv",
        "class_id,students\nG1,20x\nG2,30\n",
        "students must be a positive integer"
    );
    expectLoadFailure(
        "duplicate_room",
        "rooms.csv",
        "room_id,capacity\nR1,20\nR1,40\n",
        "duplicate room_id 'R1'"
    );
    expectLoadFailure(
        "bad_capacity",
        "rooms.csv",
        "room_id,capacity\nR1,-2\nR2,40\n",
        "capacity must be a positive integer"
    );
    expectLoadFailure(
        "duplicate_slot",
        "slots.csv",
        "slot_id\nT1\nT1\n",
        "duplicate slot_id 'T1'"
    );
    expectLoadFailure(
        "empty_course_id",
        "courses.csv",
        "course_id,course_name,teacher_id,class_id\n"
        ",Algorithms,P1,G1\n"
        "C02,Math,P2,G2\n",
        "course_id must not be empty"
    );
    expectLoadFailure(
        "duplicate_course",
        "courses.csv",
        "course_id,course_name,teacher_id,class_id\n"
        "C01,Algorithms,P1,G1\n"
        "C01,Math,P2,G2\n",
        "duplicate course_id 'C01'"
    );
    expectLoadFailure(
        "unknown_class",
        "courses.csv",
        "course_id,course_name,teacher_id,class_id\n"
        "C01,Algorithms,P1,G1\n"
        "C02,Math,P2,G9\n",
        "unknown class_id 'G9'"
    );
    expectLoadFailure(
        "unknown_teacher",
        "teacher_availability.csv",
        "teacher_id,slot_id\nP9,T1\n",
        "teacher_id 'P9' does not appear in courses.csv"
    );
    expectLoadFailure(
        "unknown_slot",
        "teacher_availability.csv",
        "teacher_id,slot_id\nP1,T9\n",
        "unknown slot_id 'T9'"
    );
    expectLoadFailure(
        "duplicate_availability",
        "teacher_availability.csv",
        "teacher_id,slot_id\nP1,T1\nP1,T1\n",
        "duplicate teacher availability"
    );

    TempDir missingDirectoryBase("missing_directory");
    DataSet data;
    std::string error;
    expect(
        !loadData(
            missingDirectoryBase.path() / "does_not_exist",
            data,
            error
        ),
        "missing input directory should be rejected"
    );
    expect(
        error.find("Cannot read input directory") != std::string::npos,
        "missing directory error was unclear: " + error
    );
}

void testLoadSixProvidedGroups(const fs::path& dataRoot) {
    struct ExpectedGroup {
        const char* name;
        std::size_t classes;
        std::size_t courses;
        std::size_t rooms;
        std::size_t slots;
        std::size_t teachers;
        std::size_t availabilityRows;
    };

    const std::vector<ExpectedGroup> expected = {
        {"group01", 3, 8, 3, 6, 4, 18},
        {"group02", 3, 8, 3, 6, 4, 18},
        {"group03", 4, 8, 2, 5, 3, 10},
        {"group04", 4, 12, 4, 8, 5, 21},
        {"group05", 5, 15, 3, 9, 6, 24},
        {"group06", 6, 20, 5, 12, 7, 29}
    };

    for (const ExpectedGroup& item : expected) {
        DataSet data;
        std::string error;
        const bool loaded = loadData(dataRoot / item.name, data, error);
        expect(
            loaded,
            std::string(item.name) + " failed to load: " + error
        );
        expect(
            data.classes.size() == item.classes &&
                data.courses.size() == item.courses &&
                data.rooms.size() == item.rooms &&
                data.slots.size() == item.slots,
            std::string(item.name) + " has unexpected record counts"
        );
        expect(
            data.teacherIds.size() == item.teachers,
            std::string(item.name) + " has unexpected teacher count"
        );

        std::size_t availabilityRows = 0;
        for (const auto& entry : data.teacherAvailability) {
            availabilityRows += entry.second.size();
        }
        expect(
            availabilityRows == item.availabilityRows,
            std::string(item.name) +
                " has unexpected availability record count"
        );

        expect(
            data.courseIndex.size() == item.courses &&
                data.classIndex.size() == item.classes &&
                data.roomIndex.size() == item.rooms &&
                data.slotSet.size() == item.slots,
            std::string(item.name) + " indexes are incomplete"
        );

        std::size_t coursesByTeacher = 0;
        for (const auto& entry : data.coursesByTeacher) {
            coursesByTeacher += entry.second.size();
            for (const std::size_t index : entry.second) {
                expect(
                    index < data.courses.size() &&
                        data.courses[index].teacherId == entry.first,
                    std::string(item.name) +
                        " has an invalid coursesByTeacher index"
                );
            }
        }
        expect(
            coursesByTeacher == item.courses,
            std::string(item.name) + " coursesByTeacher is incomplete"
        );

        std::size_t coursesByClass = 0;
        for (const auto& entry : data.coursesByClass) {
            coursesByClass += entry.second.size();
            for (const std::size_t index : entry.second) {
                expect(
                    index < data.courses.size() &&
                        data.courses[index].classId == entry.first,
                    std::string(item.name) +
                        " has an invalid coursesByClass index"
                );
            }
        }
        expect(
            coursesByClass == item.courses,
            std::string(item.name) + " coursesByClass is incomplete"
        );
    }
}

void testValidator() {
    const DataSet data = makeValidationData();
    const Schedule valid = {
        {"C01", "T1", "R1"},
        {"C02", "T2", "R2"},
        {"C03", "T2", "R1"}
    };

    std::string reason = "stale";
    expect(
        validateSchedule(data, valid, reason),
        "valid handwritten schedule was rejected: " + reason
    );
    expect(reason.empty(), "successful validation should clear reason");

    Schedule teacherConflict = valid;
    teacherConflict[1].slotId = "T1";
    expect(
        !validateSchedule(data, teacherConflict, reason),
        "teacher conflict was accepted"
    );
    expect(
        reason.find("H3") != std::string::npos,
        "teacher conflict did not report H3: " + reason
    );

    Schedule classConflict = valid;
    classConflict[2].slotId = "T1";
    classConflict[2].roomId = "R2";
    expect(
        !validateSchedule(data, classConflict, reason),
        "class conflict was accepted"
    );
    expect(
        reason.find("H4") != std::string::npos,
        "class conflict did not report H4: " + reason
    );

    Schedule roomConflict = valid;
    roomConflict[2].roomId = "R2";
    expect(
        !validateSchedule(data, roomConflict, reason),
        "room conflict was accepted"
    );
    expect(
        reason.find("H5") != std::string::npos,
        "room conflict did not report H5: " + reason
    );

    Schedule capacityFailure = valid;
    capacityFailure[1].roomId = "R3";
    expect(
        !validateSchedule(data, capacityFailure, reason),
        "capacity violation was accepted"
    );
    expect(
        reason.find("H6") != std::string::npos,
        "capacity violation did not report H6: " + reason
    );

    Schedule availabilityFailure = valid;
    availabilityFailure[1].slotId = "T3";
    expect(
        !validateSchedule(data, availabilityFailure, reason),
        "unavailable teacher slot was accepted"
    );
    expect(
        reason.find("H7") != std::string::npos,
        "availability violation did not report H7: " + reason
    );

    Schedule missingCourse = valid;
    missingCourse.pop_back();
    expect(
        !validateSchedule(data, missingCourse, reason),
        "incomplete schedule was accepted"
    );
    expect(
        reason.find("H1") != std::string::npos,
        "missing course did not report H1: " + reason
    );

    Schedule extraCourse = valid;
    extraCourse.push_back({"C03", "T3", "R2"});
    expect(
        !validateSchedule(data, extraCourse, reason),
        "extra assignment was accepted"
    );
    expect(
        reason.find("H1") != std::string::npos,
        "extra assignment did not report H1: " + reason
    );

    Schedule duplicateCourse = valid;
    duplicateCourse[2].courseId = "C02";
    expect(
        !validateSchedule(data, duplicateCourse, reason),
        "duplicate course assignment was accepted"
    );
    expect(
        reason.find("duplicate assignment") != std::string::npos,
        "duplicate course error was unclear: " + reason
    );

    Schedule unknownCourse = valid;
    unknownCourse[0].courseId = "C99";
    expect(
        !validateSchedule(data, unknownCourse, reason),
        "unknown course was accepted"
    );
    expect(
        reason.find("unknown or extra course_id") != std::string::npos,
        "unknown course error was unclear: " + reason
    );

    Schedule unknownSlot = valid;
    unknownSlot[0].slotId = "T9";
    expect(
        !validateSchedule(data, unknownSlot, reason),
        "unknown slot was accepted"
    );
    expect(
        reason.find("unknown slot_id") != std::string::npos,
        "unknown slot error was unclear: " + reason
    );

    Schedule unknownRoom = valid;
    unknownRoom[0].roomId = "R9";
    expect(
        !validateSchedule(data, unknownRoom, reason),
        "unknown room was accepted"
    );
    expect(
        reason.find("unknown room_id") != std::string::npos,
        "unknown room error was unclear: " + reason
    );
}

void testOutputWriter() {
    TempDir temporary("writer");
    const Schedule unsorted = {
        {"C03", "T1", "R1"},
        {"C01", "T2", "R2"},
        {"C02", "T1", "R1"}
    };

    const fs::path solvedFile =
        temporary.path() / "nested" / "result" / "schedule.csv";
    std::string error = "stale";
    expect(
        writeSchedule(solvedFile, true, unsorted, error),
        "solved schedule failed to write: " + error
    );
    expect(error.empty(), "successful write should clear error");
    expect(
        readText(solvedFile) ==
            "course_id,slot_id,room_id\n"
            "C01,T2,R2\n"
            "C02,T1,R1\n"
            "C03,T1,R1\n",
        "solved output format or course_id ordering is wrong"
    );

    const fs::path noSolutionFile =
        temporary.path() / "no_solution.csv";
    expect(
        writeSchedule(noSolutionFile, false, unsorted, error),
        "NO SOLUTION output failed to write: " + error
    );
    expect(
        readText(noSolutionFile) == "NO SOLUTION\n",
        "NO SOLUTION output must contain exactly one unquoted line"
    );

    const fs::path escapedFile = temporary.path() / "escaped.csv";
    const Schedule special = {{"C,1", "T\"1", "R1"}};
    expect(
        writeSchedule(escapedFile, true, special, error),
        "CSV escaping output failed: " + error
    );
    expect(
        readText(escapedFile) ==
            "course_id,slot_id,room_id\n"
            "\"C,1\",\"T\"\"1\",R1\n",
        "output writer did not escape CSV fields correctly"
    );

    const fs::path blocker = temporary.path() / "blocker";
    writeText(blocker, "not a directory");
    const fs::path blockedOutput = blocker / "schedule.csv";
    expect(
        !writeSchedule(blockedOutput, true, unsorted, error),
        "write into a path blocked by a file should fail"
    );
    expect(!error.empty(), "write failure should provide an error");
}

void testExampleSchedulePipeline(const fs::path& dataRoot) {
    TempDir temporary("pipeline");
    const fs::path groupDir = dataRoot / "group01";

    DataSet data;
    std::string error;
    expect(
        loadData(groupDir, data, error),
        "group01 failed to load: " + error
    );

    const std::vector<CsvRow> rows = readCsv(
        groupDir / "schedule_示例.csv",
        {"course_id", "slot_id", "room_id"}
    );
    Schedule example;
    for (const CsvRow& row : rows) {
        example.push_back({row[0], row[1], row[2]});
    }

    std::string reason;
    expect(
        validateSchedule(data, example, reason),
        "group01 example schedule was rejected: " + reason
    );

    const fs::path outputPath = temporary.path() / "schedule.csv";
    expect(
        writeSchedule(outputPath, true, example, error),
        "group01 example failed to write: " + error
    );
    const std::vector<CsvRow> written = readCsv(
        outputPath,
        {"course_id", "slot_id", "room_id"}
    );
    expect(written.size() == data.courses.size(), "written row count mismatch");
    for (std::size_t i = 0; i < written.size(); ++i) {
        expect(
            written[i][0] == data.courses[i].id,
            "written schedule is not sorted by course_id"
        );
    }
}

} // namespace

int main(int argc, char** argv) {
    const fs::path dataRoot =
        argc > 1 ? fs::path(argv[1]) : fs::path("data");

    struct TestCase {
        const char* name;
        void (*function)();
    };

    const std::vector<TestCase> standaloneTests = {
        {"CSV reader", testCsvReader},
        {"valid fixture loading", testLoadValidFixture},
        {"teacher with no availability is valid input",
         testNoAvailabilityIsValidInput},
        {"invalid input rejection", testLoaderRejectsInvalidInputs},
        {"independent validator", testValidator},
        {"output writer", testOutputWriter}
    };

    int failed = 0;

    for (const TestCase& test : standaloneTests) {
        try {
            test.function();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& exception) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": "
                      << exception.what() << '\n';
        }
    }

    try {
        testLoadSixProvidedGroups(dataRoot);
        std::cout << "[PASS] six provided dataset groups\n";
    } catch (const std::exception& exception) {
        ++failed;
        std::cerr << "[FAIL] six provided dataset groups: "
                  << exception.what() << '\n';
    }

    try {
        testExampleSchedulePipeline(dataRoot);
        std::cout << "[PASS] group01 example validate and write\n";
    } catch (const std::exception& exception) {
        ++failed;
        std::cerr << "[FAIL] group01 example validate and write: "
                  << exception.what() << '\n';
    }

    std::cout << "Member B checks: " << checkCount
              << ", failed test groups: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
