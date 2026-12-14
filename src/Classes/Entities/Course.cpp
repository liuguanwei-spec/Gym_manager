#include "Course.h"
#include <iostream>

Course::Course(const std::string& name,const std::string& coachName,const std::string& coachId,const std::string& courseNumber,const double price):
        name_(name)
        ,coachName_(coachName)
        ,coachId_(coachId)
        ,courseNumber_(courseNumber)
        ,price_(price){}

Course::~Course(){

}
double Course::getPrice() const {
    return price_;
}
void Course::disPlayCourseInfo(){
    std::cout << "【课程】名称: " << name_
                <<" | 课程号: " << courseNumber_
                << " | 教练名称: " << coachName_ 
                << " | 教练工号: " << coachId_
                << " | 课程价格: " << price_ << " 元" << std::endl;
}
