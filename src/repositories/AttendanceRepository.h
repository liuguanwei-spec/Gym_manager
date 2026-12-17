#pragma once

#include "database/Database.h"
#include "entities/Attendance.h"
#include <cstdint>
#include <optional>
#include <vector>

class AttendanceRepository {
    Database& db_;

public:
    explicit AttendanceRepository(Database& db);
    void insert(const Attendance& value);
    std::optional<Attendance> findById(std::int64_t bookingId);
    std::vector<Attendance> findAll();
    void update(const Attendance& value);
    void remove(std::int64_t bookingId);
    std::vector<Attendance> findByMemberId(const std::string& memberId);
};
