#pragma once
#include "Service.h"

class DashboardService : private Service {
public:
    explicit DashboardService(GymDatabase& database) : Service(database) {}

    nlohmann::json stats();
};
