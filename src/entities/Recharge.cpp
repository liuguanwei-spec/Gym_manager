#include "Recharge.h"
#include <stdexcept>

Recharge::Recharge(std::int64_t rechargeId,
            std::string memberId,
            std::int64_t amount,
            std::string createTime)
            :rechargeId_(rechargeId),
            memberId_(memberId),
            amount_(amount),
            createTime_(createTime)
            {
                if(amount < 0){
                    throw std::invalid_argument("金额必须大于0");
                }
            }

std::int64_t Recharge::getRechargeId() const {
    return rechargeId_;
}
const std::string& Recharge::getMemberId() const {
    return memberId_;
}
std::int64_t Recharge::getAmount() const {
    return amount_;
}
const std::string& Recharge::getCreateTime() const {
    return createTime_;
}
