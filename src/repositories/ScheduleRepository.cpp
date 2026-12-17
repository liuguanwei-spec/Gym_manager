#include "ScheduleRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Schedule readRow(const Database::Row& row) {
    return Schedule(std::stoll(row[0]), row[1], row[2], row[3],
              row[4], row[5], std::stoi(row[6]));
}
} // namespace

ScheduleRepository::ScheduleRepository(Database& db) : db_(db) {}

void ScheduleRepository::insert(const Schedule& value) {
    db_.execute(
        "INSERT INTO schedule (session_id, course_number, coach_id, venue_id, start_time, end_time, seats) "
        "VALUES (" + std::to_string(value.getSessionId()) + ", " + db_.quote(value.getCourseNum()) +
        ", " + db_.quote(value.getCoachId()) + ", " + db_.quote(value.getVenueId()) + ", " +
        db_.quote(value.getStarts()) + ", " + db_.quote(value.getEnds()) + ", " +
        std::to_string(value.getSeats()) + ")");
}

std::optional<Schedule> ScheduleRepository::findById(std::int64_t sessionId) {
    auto rows = db_.query(
        "SELECT session_id, course_number, coach_id, venue_id, start_time, end_time, seats FROM schedule "
        "WHERE session_id = " + std::to_string(sessionId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Schedule> ScheduleRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT session_id, course_number, coach_id, venue_id, start_time, end_time, seats FROM schedule
        ORDER BY session_id
    )");
    std::vector<Schedule> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void ScheduleRepository::update(const Schedule& value) {
    db_.execute(
        "UPDATE schedule SET course_number = " + db_.quote(value.getCourseNum()) + ", coach_id = " +
        db_.quote(value.getCoachId()) + ", venue_id = " + db_.quote(value.getVenueId()) +
        ", start_time = " + db_.quote(value.getStarts()) + ", end_time = " +
        db_.quote(value.getEnds()) + ", seats = " + std::to_string(value.getSeats()) +
        " WHERE session_id = " + std::to_string(value.getSessionId()));
}

void ScheduleRepository::remove(std::int64_t sessionId) {
    db_.execute("DELETE FROM schedule WHERE session_id = " + std::to_string(sessionId));
}

std::vector<Schedule> ScheduleRepository::findByCourseNumber(const std::string& courseNumber) {
    auto rows = db_.query(
        "SELECT session_id, course_number, coach_id, venue_id, start_time, end_time, seats FROM schedule "
        "WHERE course_number = " + db_.quote(courseNumber) + " ORDER BY start_time, session_id");
    std::vector<Schedule> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

bool ScheduleRepository::hasConflict(const Schedule& value, std::optional<std::int64_t> excludeId) {
    std::string sql =
        "SELECT EXISTS (SELECT 1 FROM schedule "
        "WHERE (coach_id = " + db_.quote(value.getCoachId()) +
        " OR venue_id = " + db_.quote(value.getVenueId()) + ")"
        " AND start_time < " + db_.quote(value.getEnds()) +
        " AND end_time > " + db_.quote(value.getStarts());
    if (excludeId) {
        sql += " AND session_id <> " + std::to_string(*excludeId);
    }
    auto rows = db_.query(sql + ")");
    return rows.at(0).at(0) == "1";
}

bool ScheduleRepository::exceedsCapacity(const std::string& venueId, int capacity) {
    auto rows = db_.query(
        "SELECT EXISTS (SELECT 1 FROM schedule WHERE venue_id = " + db_.quote(venueId) +
        " AND seats > " + std::to_string(capacity) + ")");
    return rows.at(0).at(0) == "1";
}
