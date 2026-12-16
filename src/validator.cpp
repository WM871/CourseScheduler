#include "validator.h"

#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {

bool fail(std::string& reason, const std::string& message) {
    reason = message;
    return false;
}

std::string courseLabel(
    const std::unordered_map<std::string, std::size_t>& courseLookup,
    const std::vector<Course>& courses,
    const std::string& courseId
) {
    const auto found = courseLookup.find(courseId);
    if (found == courseLookup.end()) {
        return courseId;
    }
    return courseId + " (" + courses[found->second].name + ")";
}

} // namespace

bool validateSchedule(
    const DataSet& data,
    const Schedule& schedule,
    std::string& reason
) {
    reason.clear();

    std::unordered_map<std::string, std::size_t> courseLookup;
    std::unordered_map<std::string, std::size_t> classLookup;
    std::unordered_map<std::string, std::size_t> roomLookup;
    std::unordered_set<std::string> slotLookup;

    for (std::size_t i = 0; i < data.courses.size(); ++i) {
        if (!courseLookup.emplace(data.courses[i].id, i).second) {
            return fail(
                reason,
                "Invalid DataSet: duplicate course_id '" +
                    data.courses[i].id + "'"
            );
        }
    }
    for (std::size_t i = 0; i < data.classes.size(); ++i) {
        if (!classLookup.emplace(data.classes[i].id, i).second) {
            return fail(
                reason,
                "Invalid DataSet: duplicate class_id '" +
                    data.classes[i].id + "'"
            );
        }
    }
    for (std::size_t i = 0; i < data.rooms.size(); ++i) {
        if (!roomLookup.emplace(data.rooms[i].id, i).second) {
            return fail(
                reason,
                "Invalid DataSet: duplicate room_id '" +
                    data.rooms[i].id + "'"
            );
        }
    }
    for (const std::string& slot : data.slots) {
        if (!slotLookup.insert(slot).second) {
            return fail(
                reason,
                "Invalid DataSet: duplicate slot_id '" + slot + "'"
            );
        }
    }

    if (schedule.size() < data.courses.size()) {
        return fail(
            reason,
            "H1 incomplete schedule: expected " +
                std::to_string(data.courses.size()) +
                " assignments, got " + std::to_string(schedule.size())
        );
    }
    if (schedule.size() > data.courses.size()) {
        return fail(
            reason,
            "H1 schedule contains extra assignments: expected " +
                std::to_string(data.courses.size()) +
                " assignments, got " + std::to_string(schedule.size())
        );
    }

    std::unordered_set<std::string> assignedCourses;
    std::map<std::pair<std::string, std::string>, std::string>
        teacherOccupancy;
    std::map<std::pair<std::string, std::string>, std::string>
        classOccupancy;
    std::map<std::pair<std::string, std::string>, std::string>
        roomOccupancy;

    for (const Assignment& assignment : schedule) {
        if (assignment.courseId.empty()) {
            return fail(reason, "H1 assignment has an empty course_id");
        }

        const auto courseFound = courseLookup.find(assignment.courseId);
        if (courseFound == courseLookup.end()) {
            return fail(
                reason,
                "H1 unknown or extra course_id '" +
                    assignment.courseId + "'"
            );
        }

        if (!assignedCourses.insert(assignment.courseId).second) {
            return fail(
                reason,
                "H1 duplicate assignment for course_id '" +
                    assignment.courseId + "'"
            );
        }

        const std::string label = courseLabel(
            courseLookup,
            data.courses,
            assignment.courseId
        );
        const Course& course = data.courses[courseFound->second];

        if (slotLookup.count(assignment.slotId) == 0) {
            return fail(
                reason,
                "Course " + label + " uses unknown slot_id '" +
                    assignment.slotId + "'"
            );
        }

        const auto roomFound = roomLookup.find(assignment.roomId);
        if (roomFound == roomLookup.end()) {
            return fail(
                reason,
                "Course " + label + " uses unknown room_id '" +
                    assignment.roomId + "'"
            );
        }

        const auto classFound = classLookup.find(course.classId);
        if (classFound == classLookup.end()) {
            return fail(
                reason,
                "Course " + label + " references unknown class_id '" +
                    course.classId + "'"
            );
        }

        const auto availabilityFound =
            data.teacherAvailability.find(course.teacherId);
        if (availabilityFound == data.teacherAvailability.end() ||
            availabilityFound->second.count(assignment.slotId) == 0) {
            return fail(
                reason,
                "H7 teacher '" + course.teacherId +
                    "' is not available for course " + label +
                    " at slot '" + assignment.slotId + "'"
            );
        }

        const ClassInfo& group = data.classes[classFound->second];
        const Room& room = data.rooms[roomFound->second];

        if (room.capacity < group.students) {
            return fail(
                reason,
                "H6 room '" + room.id + "' capacity " +
                    std::to_string(room.capacity) +
                    " is smaller than class '" + group.id +
                    "' students " + std::to_string(group.students) +
                    " for course " + label
            );
        }

        const auto teacherKey =
            std::make_pair(course.teacherId, assignment.slotId);
        const auto teacherInserted = teacherOccupancy.emplace(
            teacherKey,
            assignment.courseId
        );
        if (!teacherInserted.second) {
            return fail(
                reason,
                "H3 teacher '" + course.teacherId +
                    "' conflict at slot '" + assignment.slotId +
                    "' between courses '" +
                    teacherInserted.first->second + "' and '" +
                    assignment.courseId + "'"
            );
        }

        const auto classKey =
            std::make_pair(course.classId, assignment.slotId);
        const auto classInserted = classOccupancy.emplace(
            classKey,
            assignment.courseId
        );
        if (!classInserted.second) {
            return fail(
                reason,
                "H4 class '" + course.classId +
                    "' conflict at slot '" + assignment.slotId +
                    "' between courses '" +
                    classInserted.first->second + "' and '" +
                    assignment.courseId + "'"
            );
        }

        const auto roomKey =
            std::make_pair(assignment.roomId, assignment.slotId);
        const auto roomInserted = roomOccupancy.emplace(
            roomKey,
            assignment.courseId
        );
        if (!roomInserted.second) {
            return fail(
                reason,
                "H5 room '" + assignment.roomId +
                    "' conflict at slot '" + assignment.slotId +
                    "' between courses '" +
                    roomInserted.first->second + "' and '" +
                    assignment.courseId + "'"
            );
        }
    }

    for (const Course& course : data.courses) {
        if (assignedCourses.count(course.id) == 0) {
            return fail(
                reason,
                "H1 missing assignment for course_id '" +
                    course.id + "'"
            );
        }
    }

    return true;
}
