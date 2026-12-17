#pragma once

#include "repositories/CoachRepository.h"
#include "repositories/VenueRepository.h"
#include "repositories/CourseRepository.h"
#include "repositories/ScheduleRepository.h"

class CourseService {
    Database& db_;
    CoachRepository coaches_;
    VenueRepository venues_;
    CourseRepository courses_;
    ScheduleRepository schedules_;
    void validate(const Coach& value);
    void validate(const Venue& value);
    void validate(const Course& value);

public:
    explicit CourseService(Database& db);
    void addCoach(const Coach& value);
    void updateCoach(const Coach& value);
    void deleteCoach(const std::string& id);
    Coach getCoach(const std::string& id);
    std::vector<Coach> getAllCoaches();
    void addVenue(const Venue& value);
    void updateVenue(const Venue& value);
    void deleteVenue(const std::string& id);
    Venue getVenue(const std::string& id);
    std::vector<Venue> getAllVenues();
    void addCourse(const Course& value);
    void updateCourse(const Course& value);
    void deleteCourse(const std::string& id);
    Course getCourse(const std::string& id);
    std::vector<Course> getAllCourses();
};
