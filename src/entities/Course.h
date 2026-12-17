#pragma once

#include <cstdint>
#include <string>

class Course{
private:
    std::string courseNumber_;
    std::string courseName_;
    std::string coachId_;
    std::int64_t coursePrice_;
public:
    Course(const std::string& courseNumber,
        const std::string& courseName,
        const std::string& coachId,
        std::int64_t price);

    ~Course() = default;

//Getter
    const std::string& getCourseNumber() const;
    const std::string& getCourseName() const;
    const std::string& getCoachId() const;
    std::int64_t getPrice() const;
//Setter
    void setCourseName(const std::string& name);
    void setCoachId(const std::string& coachId);
    void setCoursePrise(std::int64_t value);
//计算多个课时原价
    std::int64_t calculateTotal(int units);
};
