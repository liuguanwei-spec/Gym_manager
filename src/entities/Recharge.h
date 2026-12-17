#pragma once

#include <cstdint>
#include <string>

class Recharge{
private:
    std::int64_t rechargeId_;
    std::string memberId_;
    std::int64_t amount_;
    std::string createTime_;
public:
    Recharge(std::int64_t rechargeId,
            std::string memberId,
            std::int64_t amount,
            std::string createTime);
    
    std::int64_t getRechargeId() const;
    const std::string& getMemberId() const;
    std::int64_t getAmount() const;
    const std::string& getCreateTime() const;
};
