#include "Booking.h"

Booking::Booking(std::int64_t bookingId,
                 const std::string& memberId,
                 std::int64_t sessionId,
                 const std::string& created)
    : bookingId_(bookingId),
      memberId_(memberId),
      sessionId_(sessionId),
      created_(created) {}

std::int64_t Booking::getBookingId() const {
    return bookingId_;
}

const std::string& Booking::getMemberId() const {
    return memberId_;
}

std::int64_t Booking::getSessionId() const {
    return sessionId_;
}

const std::string& Booking::getCreated() const {
    return created_;
}
