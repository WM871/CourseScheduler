#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

using namespace std;

//教学任务
struct Course {
    string id;
    string name;
    string teacherId;
    string classId;
};

//班级
struct ClassInfo {
    string id;
    int students;
};

//教室
struct Room {
    string id;
    int capacity;
};

struct DataSet {

    //原始数据
    vector<Course> courses;
    vector<ClassInfo> classes;
    vector<Room> rooms;
    vector<string> slots;

    //基础索引
    unordered_map<string, size_t> courseIndex;
    unordered_map<string, size_t> classIndex;
    unordered_map<string, size_t> roomIndex;

    //时间段快速查询
    unordered_set<string> slotSet;

    //教师信息
    unordered_set<string> teacherIds;

    //教师 -> 可用时间段集合
    unordered_map<string, unordered_set<string>> teacherAvailability;

    //教师 -> 其负责的课程下标
    unordered_map<string, vector<size_t>> coursesByTeacher;

    //班级 -> 其对应的课程下标
    unordered_map<string, vector<size_t>> coursesByClass;
};


//一项课程的最终安排
struct Assignment {
    std::string courseId;
    std::string slotId;
    std::string roomId;
};

//完整课程表
using Schedule = std::vector<Assignment>;