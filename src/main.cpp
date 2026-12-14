#include <iostream>
#include "model.h"

int main() {

    DataSet data;

    Course c;

    c.id = "C01";
    c.name = "算法基础";
    c.teacherId = "P1";
    c.classId = "G1";

    data.courses.push_back(c);

    std::cout << data.courses[0].id << '\n';

    std::cout << data.courses.size() << '\n';

    return 0;
}