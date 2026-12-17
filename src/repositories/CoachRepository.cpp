#include "CoachRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Coach readRow(const Database::Row& row) {
    return Coach(row[0], row[1], row[2], row[3]);
}
} // namespace

CoachRepository::CoachRepository(Database& db) : db_(db) {}

void CoachRepository::insert(const Coach& value) {
    db_.execute(
        "INSERT INTO coach (id, name, phone_number, coach_id) "
        "VALUES (" + db_.quote(value.getId()) + ", " + db_.quote(value.getName()) + ", " +
        db_.quote(value.getPhoneNumber()) + ", " + db_.quote(value.getCoachId()) + ")");
}

std::optional<Coach> CoachRepository::findById(const std::string& coachId) {
    auto rows = db_.query(
        "SELECT id, name, phone_number, coach_id FROM coach "
        "WHERE coach_id = " + db_.quote(coachId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Coach> CoachRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT id, name, phone_number, coach_id FROM coach
        ORDER BY coach_id
    )");
    std::vector<Coach> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void CoachRepository::update(const Coach& value) {
    db_.execute(
        "UPDATE coach SET id = " + db_.quote(value.getId()) + ", name = " + db_.quote(value.getName()) +
        ", phone_number = " + db_.quote(value.getPhoneNumber()) +
        " WHERE coach_id = " + db_.quote(value.getCoachId()));
}

void CoachRepository::remove(const std::string& coachId) {
    db_.execute("DELETE FROM coach WHERE coach_id = " + db_.quote(coachId));
}

std::optional<Coach> CoachRepository::findByPhone(const std::string& phone) {
    auto rows = db_.query(
        "SELECT id, name, phone_number, coach_id FROM coach "
        "WHERE phone_number = " + db_.quote(phone));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}
