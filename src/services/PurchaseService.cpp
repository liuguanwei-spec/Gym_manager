#include "PurchaseService.h"
#include "ServiceSupport.h"

using namespace service;

// 初始化购课和折扣计算所需的仓库.
PurchaseService::PurchaseService(Database& db)
    : db_(db), members_(db), types_(db), courses_(db), purchases_(db) {}

// 按会员折扣计算应付金额, 扣款并保存购课记录.
Purchase PurchaseService::purchaseCourse(std::int64_t purchaseId, const std::string& memberId, const std::string& courseNumber, int units, const std::string& created) {
    checkTime(created);
    Transaction tx(db_);
    auto member = required(members_.findById(memberId), "会员不存在");
    auto type = required(types_.findById(member.getTypeId()), "会员类型不存在");
    auto course = required(courses_.findById(courseNumber), "课程不存在");

    // 以数据库中的单价和折扣为准, 整单折后四舍五入到分.
    auto total = type.calculatePrice(course.calculateTotal(units));
    if (total > 0) {
        require(members_.adjustBalance(memberId, -total), "账户余额不足");
    }
    Purchase order(purchaseId, memberId, courseNumber, created, units,
                   course.getPrice(), type.getPercent(), total);
    purchases_.insert(order);
    tx.commit();
    return order;
}

// 查询会员在指定课程的剩余课时, 已预约但未签到的课时仍计入余额.
std::int64_t PurchaseService::remainingUnits(const std::string& memberId, const std::string& courseNumber) {
    return purchases_.remainingUnits(memberId, courseNumber);
}
