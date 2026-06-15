#include "Member.h"
#include <iostream>

Member::Member(const std::string& id, const std::string& name, const std::string& phone, const std::string& mId, double balance)
        :Person(id, name, phone)
        ,memberId_(mId)
        ,balance_(balance)
        {}

void Member::displayInfo(){
    std::cout << "【会员】卡号: " << memberId_
                << " | 姓名: " << name_ 
                << " | 电话: " << phone_
                << " | 余额: " << balance_ << " 元" << std::endl;
}

const std::string& Member::getMemberId()const{
        return memberId_;
}

bool Member::recharge(double amount){
        if(amount > 0){
                balance_ += amount;
                return true;
        }else{
                return false;
        }
        
}

double Member::getBalance()const{
        return balance_;
}

bool Member::deductBalance(double amount){
        if(amount > 0 && balance_ >= amount){
                balance_ -= amount;
                return true;
        }
        return false;
}
