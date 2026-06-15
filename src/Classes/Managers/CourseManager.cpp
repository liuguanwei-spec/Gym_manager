#include "CourseManager.h"
#include <algorithm>

bool CourseManager::addCourse(const std::string& name, const std::string& coachName, const std::string& coachId, const std::string& courseNumber, double price) {
    courseList_.push_back(std::make_unique<Course>(name, coachName, coachId, courseNumber, price));
    return true;
}

const std::vector<std::unique_ptr<Course>>& CourseManager::getAllCourses() const {
    return courseList_;
}

std::vector<Course*> CourseManager::searchCourses(const std::string& keyword) const {
    std::vector<Course*> results;
    for (const auto& course : courseList_) {
        if (course->getName().find(keyword) != std::string::npos || 
            course->getCourseNumber().find(keyword) != std::string::npos ||
            course->getCoachName().find(keyword) != std::string::npos) {
            results.push_back(course.get());
        }
    }
    return results;
}

bool CourseManager::deleteCourse(Course* coursePtr) {
    auto it = std::find_if(courseList_.begin(), courseList_.end(),
        [coursePtr](const std::unique_ptr<Course>& c) { return c.get() == coursePtr; });
    if (it != courseList_.end()) {
        courseList_.erase(it);
        return true;
    }
    return false;

}

std::vector<Course*> CourseManager::searchCoachCourse(const std::string& coachId) const {
    std::vector<Course*> results;
    for (const auto& course : courseList_) {
        if (course->getCoachId() == coachId) {
            results.push_back(course.get());
        }
    }
    return results;
}