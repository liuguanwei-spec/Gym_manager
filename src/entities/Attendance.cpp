#include "Attendance.h"

Attendance::Attendance(std::int64_t bookingId, const std::string& checked)
    : bookingId_(bookingId), checked_(checked) {}

std::int64_t Attendance::getBookingId() const {
    return bookingId_;
}

const std::string& Attendance::getChecked() const {
    return checked_;
}
