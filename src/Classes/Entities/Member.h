#pragma once

#include "Person.h"


class Member : public Person{

protected:
    std::string memberId_;
    std::string memberType_;
private:
    double balance_;
public:
    Member(const std::string& id, const std::string& name, const std::string& phone, const std::string& mId, double balance);

    void displayInfo() override; //重写基类
    const std::string& getMemberId() const;
    double getBalance()const;
    bool recharge(double amount); // 充值作为公开接口
    bool deductBalance(double amount); // 扣费接口（用于购买课程等）
};
