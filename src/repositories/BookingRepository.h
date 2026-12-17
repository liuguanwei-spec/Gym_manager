#pragma once

#include "database/Database.h"
#include "entities/Booking.h"
#include <cstdint>
#include <optional>
#include <vector>

class BookingRepository {
    Database& db_;

public:
    explicit BookingRepository(Database& db);
    void insert(const Booking& value);
    std::optional<Booking> findById(std::int64_t bookingId);
    std::vector<Booking> findAll();
    void update(const Booking& value);
    void remove(std::int64_t bookingId);
    std::vector<Booking> findByMemberId(const std::string& memberId);
    std::vector<Booking> findBySessionId(std::int64_t sessionId);
    std::int64_t countBySessionId(std::int64_t sessionId);
    bool exists(const std::string& memberId, std::int64_t sessionId);
    std::int64_t countPending(const std::string& memberId, const std::string& course, const std::string& now);
};
