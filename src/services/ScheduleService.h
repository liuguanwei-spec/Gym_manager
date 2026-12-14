#pragma once
#include "Service.h"

class ScheduleService : private Service {
public:
    explicit ScheduleService(GymDatabase& database) : Service(database) {}

    nlohmann::json list();
    nlohmann::json create(const nlohmann::json& body);
    nlohmann::json cancel(const std::string& key);
};
