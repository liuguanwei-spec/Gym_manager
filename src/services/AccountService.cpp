#include "AccountService.h"
#include "ServiceSupport.h"

using namespace service;

AccountService::AccountService(Database& db)
    : db_(db), members_(db), recharges_(db), purchases_(db) {}

void AccountService::recharge(const Recharge& record) {
    checkTime(record.getCreateTime());
    require(record.getAmount() > 0, "充值金额必须大于0");
    Transaction tx(db_);
    require(members_.adjustBalance(record.getMemberId(), record.getAmount()), "会员不存在");
    recharges_.insert(record);
    tx.commit();
}

std::int64_t AccountService::getBalance(const std::string& memberId) {
    return required(members_.findById(memberId), "会员不存在").getBalance();
}

std::vector<Recharge> AccountService::getRechargeRecords(const std::string& memberId) {
    return recharges_.findByMemberId(memberId);
}

std::vector<Purchase> AccountService::getConsumptionRecords(const std::string& memberId) {
    return purchases_.findByMemberId(memberId);
}
