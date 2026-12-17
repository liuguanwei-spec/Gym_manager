#pragma once

#include "repositories/MemberRepository.h"
#include "repositories/ScheduleRepository.h"
#include "repositories/BookingRepository.h"
#include "repositories/AttendanceRepository.h"
#include "repositories/PurchaseRepository.h"

class BookingService {
    Database& db_;
    MemberRepository members_;
    ScheduleRepository schedules_;
    BookingRepository bookings_;
    AttendanceRepository attendance_;
    PurchaseRepository purchases_;

public:
    explicit BookingService(Database& db);
    void book(const Booking& booking);
    void cancelBooking(std::int64_t bookingId, const std::string& now);
    void checkIn(const Attendance& record);
    Booking getBooking(std::int64_t bookingId);
    std::vector<Booking> getMemberBookings(const std::string& memberId);
    std::vector<Booking> getSessionBookings(std::int64_t sessionId);
    std::vector<Attendance> getAttendanceRecords(const std::string& memberId);
};
