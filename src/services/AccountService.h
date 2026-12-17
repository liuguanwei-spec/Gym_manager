#pragma once

#include "repositories/MemberRepository.h"
#include "repositories/RechargeRepository.h"
#include "repositories/PurchaseRepository.h"

class AccountService {
    Database& db_;
    MemberRepository members_;
    RechargeRepository recharges_;
    PurchaseRepository purchases_;

public:
    explicit AccountService(Database& db);
    void recharge(const Recharge& record);
    std::int64_t getBalance(const std::string& memberId);
    std::vector<Recharge> getRechargeRecords(const std::string& memberId);
    std::vector<Purchase> getConsumptionRecords(const std::string& memberId);
};
