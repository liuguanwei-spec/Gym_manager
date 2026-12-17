#include "RechargeRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Recharge readRow(const Database::Row& row) {
    return Recharge(std::stoll(row[0]), row[1], std::stoll(row[2]), row[3]);
}
} // namespace

RechargeRepository::RechargeRepository(Database& db) : db_(db) {}

void RechargeRepository::insert(const Recharge& value) {
    db_.execute(
        "INSERT INTO recharge (recharge_id, member_id, amount, create_time) "
        "VALUES (" + std::to_string(value.getRechargeId()) + ", " + db_.quote(value.getMemberId()) +
        ", " + std::to_string(value.getAmount()) + ", " + db_.quote(value.getCreateTime()) + ")");
}

std::optional<Recharge> RechargeRepository::findById(std::int64_t rechargeId) {
    auto rows = db_.query(
        "SELECT recharge_id, member_id, amount, create_time FROM recharge "
        "WHERE recharge_id = " + std::to_string(rechargeId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Recharge> RechargeRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT recharge_id, member_id, amount, create_time FROM recharge
        ORDER BY recharge_id
    )");
    std::vector<Recharge> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void RechargeRepository::update(const Recharge& value) {
    db_.execute(
        "UPDATE recharge SET member_id = " + db_.quote(value.getMemberId()) + ", amount = " +
        std::to_string(value.getAmount()) + ", create_time = " + db_.quote(value.getCreateTime()) +
        " WHERE recharge_id = " + std::to_string(value.getRechargeId()));
}

void RechargeRepository::remove(std::int64_t rechargeId) {
    db_.execute("DELETE FROM recharge WHERE recharge_id = " + std::to_string(rechargeId));
}

std::vector<Recharge> RechargeRepository::findByMemberId(const std::string& memberId) {
    auto rows = db_.query(
        "SELECT recharge_id, member_id, amount, create_time FROM recharge "
        "WHERE member_id = " + db_.quote(memberId) + " ORDER BY create_time DESC, recharge_id DESC");
    std::vector<Recharge> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}
