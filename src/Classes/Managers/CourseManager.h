#pragma once
#include "Course.h"
#include <vector>
#include <memory>
#include <string>

class CourseManager {
private:
    std::vector<std::unique_ptr<Course>> courseList_;
public:
    CourseManager() = default;
    ~CourseManager() = default;

    CourseManager(const CourseManager&) = delete;
    CourseManager& operator=(const CourseManager&) = delete;

    // 核心业务逻辑
    bool addCourse(const std::string& name, const std::string& coachName, const std::string& coachId, const std::string& courseNumber, double price);
    const std::vector<std::unique_ptr<Course>>& getAllCourses() const;
    std::vector<Course*> searchCourses(const std::string& keyword) const;
    bool deleteCourse(Course* coursePtr);
    std::vector<Course*> searchCoachCourse(const std::string& coachId) const;
        bool purchaseCourse(const std::string& memberId, const std::string& courseNumber);

};
