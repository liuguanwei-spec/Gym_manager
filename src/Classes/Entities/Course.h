#pragma once
#include <string>
#include <vector>

class Course{
protected:
    std::string name_;
    std::string coachName_;
    std::string coachId_;
    std::string courseNumber_;
    std::string classRoom;
private:
    double price_;
public:
    Course(const std::string& name,const std::string& coachName,const std::string& coachId,const std::string& courseNumber,const double price);
    ~Course();
    double getPrice() const;
    void disPlayCourseInfo();

    const std::string& getName() const { return name_; }
    const std::string& getCourseNumber() const { return courseNumber_; }
    const std::string& getCoachName() const { return coachName_; }
    const std::string& getCoachId() const {return coachId_;}

    void setName(const std::string& name) { name_ = name; }
    void setCoachName(const std::string& coachName) { coachName_ = coachName; }
    void setCoachId(const std::string& coachId) { coachId_ = coachId; }
    void setCourseNumber(const std::string& courseNumber) { courseNumber_ = courseNumber; }
    void setPrice(double price) { price_ = price; }
};
