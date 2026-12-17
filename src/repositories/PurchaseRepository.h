#pragma once

#include "database/Database.h"
#include "entities/Purchase.h"
#include <cstdint>
#include <optional>
#include <vector>

class PurchaseRepository {
    Database& db_;

public:
    explicit PurchaseRepository(Database& db);
    void insert(const Purchase& value);
    std::optional<Purchase> findById(std::int64_t purchaseId);
    std::vector<Purchase> findAll();
    void update(const Purchase& value);
    void remove(std::int64_t purchaseId);
    std::vector<Purchase> findByMemberId(const std::string& memberId);

    // 按会员和课程汇总购课数, 每次签到核销一课时, 未签到的预约不扣课.
    std::int64_t remainingUnits(const std::string& memberId, const std::string& courseNumber);
};
