#include "AccountService.h"
#include "ServiceSupport.h"

using namespace service;

// 初始化会员账户和交易记录查询所需的仓库.
AccountService::AccountService(Database& db)
    : db_(db), members_(db), recharges_(db), purchases_(db) {}

// 校验充值金额和时间, 在同一事务中增加余额并记录充值流水.
void AccountService::recharge(const Recharge& record) {
    checkTime(record.getCreateTime());
    require(record.getAmount() > 0, "充值金额必须大于0");
    Transaction tx(db_);
    require(members_.adjustBalance(record.getMemberId(), record.getAmount()), "会员不存在");
    recharges_.insert(record);
    tx.commit();
}

// 查询会员账户余额, 单位为分.
std::int64_t AccountService::getBalance(const std::string& memberId) {
    return required(members_.findById(memberId), "会员不存在").getBalance();
}

// 查询指定会员的充值记录.
std::vector<Recharge> AccountService::getRechargeRecords(const std::string& memberId) {
    return recharges_.findByMemberId(memberId);
}

// 查询指定会员的购课消费记录.
std::vector<Purchase> AccountService::getConsumptionRecords(const std::string& memberId) {
    return purchases_.findByMemberId(memberId);
}
