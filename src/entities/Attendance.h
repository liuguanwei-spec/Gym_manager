#pragma once

#include <string>
#include <cstdint>

class Attendance {
private:
    std::int64_t bookingId_;
    std::string checked_;

public:
    Attendance(std::int64_t bookingId,
               const std::string& checked);

    std::int64_t getBookingId() const;

    const std::string& getChecked() const;
};
