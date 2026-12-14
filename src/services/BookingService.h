#pragma once
#include "Service.h"

class BookingService : private Service {
public:
    explicit BookingService(GymDatabase& database) : Service(database) {}

    nlohmann::json list(const std::string& memberId);
    nlohmann::json reserve(const nlohmann::json& body);
    nlohmann::json cancel(const std::string& key);
    nlohmann::json checkIn(const std::string& key);
};
