#pragma once

#include "Person.h"
#include <cstdint>

class Member : public Person {
private:
    std::string memberId_;
    int typeId_;
    std::int64_t balance_;

public:
    Member(const std::string& id,
           const std::string& name,
           const std::string& phone,
           const std::string& memberId,
           int typeId,
           std::int64_t balance = 0);

    const std::string& getIdentifier() const override;

    // Getter
    const std::string& getMemberId() const;
    int getTypeId() const;
    std::int64_t getBalance() const;

    // Setter
    void setTypeId(int type);

    // 余额检查
    bool canAfford(std::int64_t amount) const;
};
