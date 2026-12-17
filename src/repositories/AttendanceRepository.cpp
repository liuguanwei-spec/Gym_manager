#include "AttendanceRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Attendance readRow(const Database::Row& row) {
    return Attendance(std::stoll(row[0]), row[1]);
}
} // namespace

AttendanceRepository::AttendanceRepository(Database& db) : db_(db) {}

void AttendanceRepository::insert(const Attendance& value) {
    db_.execute(
        "INSERT INTO attendance (booking_id, checked) "
        "VALUES (" + std::to_string(value.getBookingId()) + ", " + db_.quote(value.getChecked()) +
        ")");
}

std::optional<Attendance> AttendanceRepository::findById(std::int64_t bookingId) {
    auto rows = db_.query(
        "SELECT booking_id, checked FROM attendance "
        "WHERE booking_id = " + std::to_string(bookingId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Attendance> AttendanceRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT booking_id, checked FROM attendance
        ORDER BY booking_id
    )");
    std::vector<Attendance> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void AttendanceRepository::update(const Attendance& value) {
    db_.execute(
        "UPDATE attendance SET checked = " + db_.quote(value.getChecked()) +
        " WHERE booking_id = " + std::to_string(value.getBookingId()));
}

void AttendanceRepository::remove(std::int64_t bookingId) {
    db_.execute("DELETE FROM attendance WHERE booking_id = " + std::to_string(bookingId));
}

std::vector<Attendance> AttendanceRepository::findByMemberId(const std::string& memberId) {
    auto rows = db_.query(
        "SELECT a.booking_id, a.checked FROM attendance a "
        "JOIN booking b ON b.booking_id = a.booking_id "
        "WHERE b.member_id = " + db_.quote(memberId) +
        " ORDER BY a.checked DESC, a.booking_id DESC");
    std::vector<Attendance> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}
