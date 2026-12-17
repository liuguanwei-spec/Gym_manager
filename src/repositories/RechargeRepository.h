#pragma once

#include "database/Database.h"
#include "entities/Recharge.h"
#include <cstdint>
#include <optional>
#include <vector>

class RechargeRepository {
    Database& db_;

public:
    explicit RechargeRepository(Database& db);
    void insert(const Recharge& value);
    std::optional<Recharge> findById(std::int64_t rechargeId);
    std::vector<Recharge> findAll();
    void update(const Recharge& value);
    void remove(std::int64_t rechargeId);
    std::vector<Recharge> findByMemberId(const std::string& memberId);
};
