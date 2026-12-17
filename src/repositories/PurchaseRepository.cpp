#include "PurchaseRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Purchase readRow(const Database::Row& row) {
    return Purchase(std::stoll(row[0]), row[1], row[2], row[3],
              std::stoi(row[4]), std::stoll(row[5]), std::stoi(row[6]), std::stoll(row[7]));
}
} // namespace

PurchaseRepository::PurchaseRepository(Database& db) : db_(db) {}

void PurchaseRepository::insert(const Purchase& value) {
    db_.execute(
        "INSERT INTO purchase (purchase_id, member_id, course_number, create_time, units, price, percent, total) "
        "VALUES (" + std::to_string(value.getPurchaseId()) + ", " + db_.quote(value.getMemberId()) +
        ", " + db_.quote(value.getCourseNum()) + ", " + db_.quote(value.getCreated()) + ", " +
        std::to_string(value.getUnits()) + ", " + std::to_string(value.getPrice()) + ", " +
        std::to_string(value.getPercent()) + ", " + std::to_string(value.getTotal()) + ")");
}

std::optional<Purchase> PurchaseRepository::findById(std::int64_t purchaseId) {
    auto rows = db_.query(
        "SELECT purchase_id, member_id, course_number, create_time, units, price, percent, total FROM purchase "
        "WHERE purchase_id = " + std::to_string(purchaseId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Purchase> PurchaseRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT purchase_id, member_id, course_number, create_time, units, price, percent, total FROM purchase
        ORDER BY purchase_id
    )");
    std::vector<Purchase> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void PurchaseRepository::update(const Purchase& value) {
    db_.execute(
        "UPDATE purchase SET member_id = " + db_.quote(value.getMemberId()) + ", course_number = " +
        db_.quote(value.getCourseNum()) + ", create_time = " + db_.quote(value.getCreated()) +
        ", units = " + std::to_string(value.getUnits()) + ", price = " +
        std::to_string(value.getPrice()) + ", percent = " + std::to_string(value.getPercent()) +
        ", total = " + std::to_string(value.getTotal()) +
        " WHERE purchase_id = " + std::to_string(value.getPurchaseId()));
}

void PurchaseRepository::remove(std::int64_t purchaseId) {
    db_.execute("DELETE FROM purchase WHERE purchase_id = " + std::to_string(purchaseId));
}

std::vector<Purchase> PurchaseRepository::findByMemberId(const std::string& memberId) {
    auto rows = db_.query(
        "SELECT purchase_id, member_id, course_number, create_time, units, price, percent, total FROM purchase "
        "WHERE member_id = " + db_.quote(memberId) + " ORDER BY create_time DESC, purchase_id DESC");
    std::vector<Purchase> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

std::int64_t PurchaseRepository::remainingUnits(const std::string& memberId, const std::string& courseNumber) {
    auto rows = db_.query(
        "SELECT COALESCE(SUM(units), 0) - ( "
        "    SELECT COUNT(*) FROM attendance a "
        "    JOIN booking b ON b.booking_id = a.booking_id "
        "    JOIN schedule s ON s.session_id = b.session_id "
        "    WHERE b.member_id = " + db_.quote(memberId) + " AND s.course_number = " +
        db_.quote(courseNumber) +
        " ) "
        "FROM purchase WHERE member_id = " + db_.quote(memberId) + " AND course_number = " +
        db_.quote(courseNumber));
    return std::stoll(rows.at(0).at(0));
}
