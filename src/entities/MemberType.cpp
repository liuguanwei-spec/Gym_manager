#include "MemberType.h"
#include <stdexcept>

MemberType::MemberType(int typeId,
                        const std::string& typeName,
                        int percent)
                    : typeId_(typeId),
                      typeName_(typeName),
                      percent_(percent){
                        if(percent < 1 || percent > 100){
                            throw std::invalid_argument("折扣比例无效");
                        }
                      }

int MemberType::getTypeId() const {
    return typeId_;
}
const std::string& MemberType::getTypeName() const {
    return typeName_;
}
int MemberType::getPercent() const {
    return percent_;
}

//Setter
void MemberType::setTypeName(const std::string& typeName) {
    typeName_ = typeName;
}
void MemberType::setPercent(int percent) {
    if(percent < 1 || percent > 100){
        throw std::invalid_argument("折扣比例无效");
    }
    percent_ = percent;
}
std::int64_t MemberType::calculatePrice(std::int64_t price) {
    if (price < 0){
        throw std::invalid_argument("金额必须为正数");
    }
    return (price * percent_ + 50) / 100;
}
