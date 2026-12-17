#pragma once

#include "repositories/ScheduleRepository.h"
#include "repositories/CourseRepository.h"
#include "repositories/CoachRepository.h"
#include "repositories/VenueRepository.h"
#include "repositories/BookingRepository.h"

class ScheduleService {
    Database& db_;
    ScheduleRepository schedules_;
    CourseRepository courses_;
    CoachRepository coaches_;
    VenueRepository venues_;
    BookingRepository bookings_;
    void validate(const Schedule& value, bool editing);

public:
    explicit ScheduleService(Database& db);
    void addSchedule(const Schedule& value);
    void updateSchedule(const Schedule& value);
    void deleteSchedule(std::int64_t sessionId);
    Schedule getSchedule(std::int64_t sessionId);
    std::vector<Schedule> getAllSchedules();
    std::vector<Schedule> getCourseSchedules(const std::string& courseNumber);
};
