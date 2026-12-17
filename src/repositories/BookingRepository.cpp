#include "BookingRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Booking readRow(const Database::Row& row) {
    return Booking(std::stoll(row[0]), row[1], std::stoll(row[2]), row[3]);
}
} // namespace

BookingRepository::BookingRepository(Database& db) : db_(db) {}

void BookingRepository::insert(const Booking& value) {
    db_.execute(
        "INSERT INTO booking (booking_id, member_id, session_id, created) "
        "VALUES (" + std::to_string(value.getBookingId()) + ", " + db_.quote(value.getMemberId()) +
        ", " + std::to_string(value.getSessionId()) + ", " + db_.quote(value.getCreated()) + ")");
}

std::optional<Booking> BookingRepository::findById(std::int64_t bookingId) {
    auto rows = db_.query(
        "SELECT booking_id, member_id, session_id, created FROM booking "
        "WHERE booking_id = " + std::to_string(bookingId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Booking> BookingRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT booking_id, member_id, session_id, created FROM booking
        ORDER BY booking_id
    )");
    std::vector<Booking> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void BookingRepository::update(const Booking& value) {
    db_.execute(
        "UPDATE booking SET member_id = " + db_.quote(value.getMemberId()) + ", session_id = " +
        std::to_string(value.getSessionId()) + ", created = " + db_.quote(value.getCreated()) +
        " WHERE booking_id = " + std::to_string(value.getBookingId()));
}

void BookingRepository::remove(std::int64_t bookingId) {
    db_.execute("DELETE FROM booking WHERE booking_id = " + std::to_string(bookingId));
}

std::vector<Booking> BookingRepository::findByMemberId(const std::string& memberId) {
    auto rows = db_.query(
        "SELECT booking_id, member_id, session_id, created FROM booking "
        "WHERE member_id = " + db_.quote(memberId) + " ORDER BY created DESC, booking_id DESC");
    std::vector<Booking> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

std::vector<Booking> BookingRepository::findBySessionId(std::int64_t sessionId) {
    auto rows = db_.query(
        "SELECT booking_id, member_id, session_id, created FROM booking "
        "WHERE session_id = " + std::to_string(sessionId) + " ORDER BY created, booking_id");
    std::vector<Booking> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

std::int64_t BookingRepository::countBySessionId(std::int64_t sessionId) {
    auto rows = db_.query(
        "SELECT COUNT(*) FROM booking "
        "WHERE session_id = " + std::to_string(sessionId));
    return std::stoll(rows.at(0).at(0));
}

bool BookingRepository::exists(const std::string& memberId, std::int64_t sessionId) {
    auto rows = db_.query(
        "SELECT EXISTS (SELECT 1 FROM booking "
        "WHERE member_id = " + db_.quote(memberId) + " AND session_id = " +
        std::to_string(sessionId) + ")");
    return std::stoll(rows.at(0).at(0)) != 0;
}

std::int64_t BookingRepository::countPending(const std::string& memberId, const std::string& course, const std::string& now) {
    auto rows = db_.query(
        "SELECT COUNT(*) FROM booking b "
        "JOIN schedule s ON s.session_id = b.session_id "
        "LEFT JOIN attendance a ON a.booking_id = b.booking_id "
        "WHERE a.booking_id IS NULL AND b.member_id = " + db_.quote(memberId) +
        " AND s.course_number = " + db_.quote(course) +
        " AND s.end_time > " + db_.quote(now));
    return std::stoll(rows.at(0).at(0));
}
