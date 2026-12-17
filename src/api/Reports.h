#pragma once
#include "Json.h"
#include "repositories/ReportRepository.h"

namespace api {
class Reports {
    ReportRepository repo_;
public:
    explicit Reports(Database& db) : repo_(db) {}
    Json members(const std::string& q);
    Json memberTypes(const std::string& q, bool admin);
    Json coaches(const std::string& q, bool admin);
    Json venues(const std::string& q);
    Json courses(const std::string& q);
    Json recharges(const std::string& memberId);
    Json purchases(const std::string& memberId, bool dashboard = false);
    Json credits(const std::string& memberId);
    Json schedules(bool dashboard = false);
    Json bookings(const std::string& memberId);
    Json stats();
    Json daily();
};
} // namespace api
