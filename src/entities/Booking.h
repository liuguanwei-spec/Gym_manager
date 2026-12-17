#pragma once

#include <string>
#include <cstdint>

class Booking {
private:
    std::int64_t bookingId_;
    std::string memberId_;
    std::int64_t sessionId_;
    std::string created_;

public:
    Booking(std::int64_t bookingId,
            const std::string& memberId,
            std::int64_t sessionId,
            const std::string& created);

    std::int64_t getBookingId() const;

    const std::string& getMemberId() const;

    std::int64_t getSessionId() const;

    const std::string& getCreated() const;
};