#pragma once
#include "Service.h"

class AccountService : private Service {
public:
    explicit AccountService(GymDatabase& database) : Service(database) {}

    nlohmann::json recharge(const std::string& key, const nlohmann::json& body);
    nlohmann::json purchase(const nlohmann::json& body);
    nlohmann::json purchases(const std::string& memberId);
    nlohmann::json recharges(const std::string& memberId);
    nlohmann::json credits(const std::string& memberId);

private:
    double balance(const std::string& card);
};
