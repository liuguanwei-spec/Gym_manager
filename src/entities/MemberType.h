#pragma once

#include <cstdint>
#include <string>

class MemberType
{
private:
    int typeId_;
    std::string typeName_;
    int percent_;
public:
    MemberType(int typeId, const std::string& typeName, int percent);
    ~MemberType()=default;
//Getter
    int getTypeId() const;
    const std::string& getTypeName() const;
    int getPercent() const;
//Setter
    void setTypeName(const std::string& typeName);
    void setPercent(int percent);
//计算折扣价格
    std::int64_t calculatePrice(std::int64_t price);
};
