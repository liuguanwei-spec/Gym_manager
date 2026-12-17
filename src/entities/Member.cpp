#include "Member.h"

Member::Member(const std::string& id,
               const std::string& name,
               const std::string& phone,
               const std::string& memberId,
               int typeId,
               std::int64_t balance)
    : Person(name, id, phone),
      memberId_(memberId),
      typeId_(typeId),
      balance_(balance) {}

const std::string& Member::getIdentifier() const {
    return memberId_;
}

const std::string& Member::getMemberId() const {
    return memberId_;
}

int Member::getTypeId() const {
    return typeId_;
}

std::int64_t Member::getBalance() const {
    return balance_;
}

void Member::setTypeId(int type) {
    typeId_ = type;
}

bool Member::canAfford(std::int64_t amount) const {
    return amount > 0 && amount <= balance_;
}
