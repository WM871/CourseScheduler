#include "solver.h"

Domains generateDomains(const DataSet& data) {

    Domains domains(data.courses.size());

    for (std::size_t i = 0; i < data.courses.size(); ++i) {

        const Course& course = data.courses[i];
        const ClassInfo& group = data.classes.at(
            data.classIndex.at(course.classId)
        );

        auto available = data.teacherAvailability.find(course.teacherId);

        if (available == data.teacherAvailability.end()) {
            continue;
        }

        for (const auto& slot : data.slots) {
            if (available->second.count(slot) == 0) {
                continue;
            }
            for (const Room& room : data.rooms) {
                if (room.capacity >= group.students) {
                    domains[i].push_back({slot,room.id});
                }
            }
        }
    }

    return domains;
}