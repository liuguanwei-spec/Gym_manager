#include "Coach.h"
#include <string>
#include <iostream>

Coach::Coach(const std::string& id, const std::string& name, const std::string& phone, const std::string& coachId)
    :Person(id,name,phone)
    ,coachId_(coachId){}

void Coach::displayInfo(){
    std::cout << "【教练】工号: " << coachId_ 
              << " | 姓名: " << name_ 
              << " | 电话: " << phone_ 
              << " | 身份证: " << id_ << std::endl;
}