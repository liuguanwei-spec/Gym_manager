#include "MemberTypeRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
MemberType readRow(const Database::Row& row) {
    return MemberType(std::stoi(row[0]), row[1], std::stoi(row[2]));
}
} // namespace

MemberTypeRepository::MemberTypeRepository(Database& db) : db_(db) {}

void MemberTypeRepository::insert(const MemberType& value) {
    db_.execute(
        "INSERT INTO member_type (type_id, type_name, percent) "
        "VALUES (" + std::to_string(value.getTypeId()) + ", " + db_.quote(value.getTypeName()) +
        ", " + std::to_string(value.getPercent()) + ")");
}

std::optional<MemberType> MemberTypeRepository::findById(int typeId) {
    auto rows = db_.query(
        "SELECT type_id, type_name, percent FROM member_type "
        "WHERE type_id = " + std::to_string(typeId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<MemberType> MemberTypeRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT type_id, type_name, percent FROM member_type
        ORDER BY type_id
    )");
    std::vector<MemberType> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void MemberTypeRepository::update(const MemberType& value) {
    db_.execute(
        "UPDATE member_type SET type_name = " + db_.quote(value.getTypeName()) + ", percent = " +
        std::to_string(value.getPercent()) +
        " WHERE type_id = " + std::to_string(value.getTypeId()));
}

void MemberTypeRepository::remove(int typeId) {
    db_.execute("DELETE FROM member_type WHERE type_id = " + std::to_string(typeId));
}
