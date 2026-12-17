#pragma once

#include "database/Database.h"
#include "entities/Schedule.h"
#include <cstdint>
#include <optional>
#include <vector>

class ScheduleRepository {
    Database& db_;

public:
    explicit ScheduleRepository(Database& db);
    void insert(const Schedule& value);
    std::optional<Schedule> findById(std::int64_t sessionId);
    std::vector<Schedule> findAll();
    void update(const Schedule& value);
    void remove(std::int64_t sessionId);
    std::vector<Schedule> findByCourseNumber(const std::string& courseNumber);

    // 相邻时段不冲突. 修改排课时传入原排课编号, 排除自身.
    bool hasConflict(const Schedule& value, std::optional<std::int64_t> excludeId = std::nullopt);
    bool exceedsCapacity(const std::string& venueId, int capacity);
};
