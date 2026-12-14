#pragma once
#include "Service.h"

class CourseService : private Service {
public:
    explicit CourseService(GymDatabase& database) : Service(database) {}

    nlohmann::json listCourses(const std::string& keyword);
    nlohmann::json removeCourse(const std::string& key);
    nlohmann::json listCoaches(const std::string& keyword);
    nlohmann::json removeCoach(const std::string& key);
    nlohmann::json listVenues(const std::string& keyword);
    nlohmann::json removeVenue(const std::string& key);
    nlohmann::json createCourse(const nlohmann::json& body);
    nlohmann::json updateCourse(const std::string& key, const nlohmann::json& body);
    nlohmann::json createCoach(const nlohmann::json& body);
    nlohmann::json updateCoach(const std::string& key, const nlohmann::json& body);
    nlohmann::json createVenue(const nlohmann::json& body);
    nlohmann::json updateVenue(const std::string& key, const nlohmann::json& body);

private:
    static const Directory courses;
    static const Directory coaches;
    static const Directory venues;
};
