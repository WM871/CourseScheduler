#include <cassert>
#include <iostream>
#include "solver.h"

int main() {

    DataSet data;

    data.courses = {
        {"C01", "Algorithms", "P1", "G1"},
        {"C02", "Math", "P2", "G2"},
        {"C03", "Programming", "P3", "G1"},
        {"C04", "Physics", "P1", "G3"}
    };

    data.classes = {
        {"G1", 25},
        {"G2", 40},
        {"G3", 60}
    };

    data.classIndex = {
        {"G1", 0},
        {"G2", 1},
        {"G3", 2}
    };

    data.rooms = {
        {"R1", 25},
        {"R2", 50}
    };

    data.slots = {"T1", "T2"};

    data.teacherAvailability = {
        {"P1", {"T1", "T2"}},
        {"P2", {"T2"}}
    };

    const Domains domains = generateDomains(data);

    //自动检查结果
    assert(domains.size() == 4);

    assert(domains[0].size() == 4);

    assert(domains[1].size() == 1);
    assert(domains[1][0].slotId == "T2");
    assert(domains[1][0].roomId == "R2");

    assert(domains[2].empty());
    assert(domains[3].empty());

    for (std::size_t i = 0; i < domains.size(); ++i) {
        std::cout << data.courses[i].id << ": " << domains[i].size() << '\n';
        for (const Candidate& c : domains[i]) {
            std::cout << "  " << c.slotId << ", " << c.roomId << '\n';
        }
    }

    std::cout << "Domain tests passed.\n";
}