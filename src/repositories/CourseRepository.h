#pragma once

#include "database/Database.h"
#include "entities/Course.h"
#include <cstdint>
#include <optional>
#include <vector>

class CourseRepository {
    Database& db_;

public:
    explicit CourseRepository(Database& db);
    void insert(const Course& value);
    std::optional<Course> findById(const std::string& courseNumber);
    std::vector<Course> findAll();
    void update(const Course& value);
    void remove(const std::string& courseNumber);
    std::vector<Course> findByCoachId(const std::string& coachId);
};
