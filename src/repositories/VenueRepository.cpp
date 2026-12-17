#include "VenueRepository.h"

namespace {
// 读取顺序对应 SELECT 列表和实体构造函数参数.
Venue readRow(const Database::Row& row) {
    return Venue(row[0], row[1], std::stoi(row[2]));
}
} // namespace

VenueRepository::VenueRepository(Database& db) : db_(db) {}

void VenueRepository::insert(const Venue& value) {
    db_.execute(
        "INSERT INTO venue (venue_id, venue_name, capacity) "
        "VALUES (" + db_.quote(value.getVenueId()) + ", " + db_.quote(value.getVenueName()) + ", " +
        std::to_string(value.getCapacity()) + ")");
}

std::optional<Venue> VenueRepository::findById(const std::string& venueId) {
    auto rows = db_.query(
        "SELECT venue_id, venue_name, capacity FROM venue "
        "WHERE venue_id = " + db_.quote(venueId));
    if (rows.empty()) return std::nullopt;
    return readRow(rows.front());
}

std::vector<Venue> VenueRepository::findAll() {
    auto rows = db_.query(R"(
        SELECT venue_id, venue_name, capacity FROM venue
        ORDER BY venue_id
    )");
    std::vector<Venue> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(readRow(row));
    }
    return result;
}

void VenueRepository::update(const Venue& value) {
    db_.execute(
        "UPDATE venue SET venue_name = " + db_.quote(value.getVenueName()) + ", capacity = " +
        std::to_string(value.getCapacity()) +
        " WHERE venue_id = " + db_.quote(value.getVenueId()));
}

void VenueRepository::remove(const std::string& venueId) {
    db_.execute("DELETE FROM venue WHERE venue_id = " + db_.quote(venueId));
}
