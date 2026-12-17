#include "MemberRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Member readRow(const Database::Row& row) {
    return Member(row[0], row[1], row[2], row[3],
              std::stoi(row[4]), std::stoll(row[5]));
}
} // namespace

MemberRepository::MemberRepository(Database& db) : db_(db) {}

void MemberRepository::insert(const Member& value) {
    db_.execute(
        "INSERT INTO member (id, name, phone_number, member_id, type_id, balance) "
        "VALUES (" + db_.quote(value.getId()) + ", " + db_.quote(value.getName()) + ", " +
        db_.quote(value.getPhoneNumber()) + ", " + db_.quote(value.getMemberId()) + ", " +
        std::to_string(value.getTypeId()) + ", " + std::to_string(value.getBalance()) + ")");
}

std::optional<Member> MemberRepository::findById(const std::string& memberId) {
    auto rows = db_.query(
        "SELECT id, name, phone_number, member_id, type_id, balance FROM member "
        "WHERE member_id = " + db_.quote(memberId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Member> MemberRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT id, name, phone_number, member_id, type_id, balance FROM member
        ORDER BY member_id
    )");
    std::vector<Member> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void MemberRepository::update(const Member& value) {
    db_.execute(
        "UPDATE member SET id = " + db_.quote(value.getId()) + ", name = " + db_.quote(value.getName()) +
        ", phone_number = " + db_.quote(value.getPhoneNumber()) + ", type_id = " +
        std::to_string(value.getTypeId()) + ", balance = " + std::to_string(value.getBalance()) +
        " WHERE member_id = " + db_.quote(value.getMemberId()));
}

void MemberRepository::remove(const std::string& memberId) {
    db_.execute("DELETE FROM member WHERE member_id = " + db_.quote(memberId));
}

std::optional<Member> MemberRepository::findByPhone(const std::string& phone) {
    auto rows = db_.query(
        "SELECT id, name, phone_number, member_id, type_id, balance FROM member "
        "WHERE phone_number = " + db_.quote(phone));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

bool MemberRepository::adjustBalance(const std::string& memberId, std::int64_t delta) {
    db_.execute(
        "UPDATE member SET balance = balance + " + std::to_string(delta) +
        " WHERE member_id = " + db_.quote(memberId) + " AND balance + " + std::to_string(delta) +
        " >= 0");
    return db_.changes() == 1;
}
