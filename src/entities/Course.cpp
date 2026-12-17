#include "Course.h"
#include <stdexcept>

Course::Course(const std::string& courseNumber,
        const std::string& courseName,
        const std::string& coachId,
        std::int64_t price)
        : courseNumber_(courseNumber),
         courseName_(courseName),
         coachId_(coachId),
         coursePrice_(price)
        {
            if (price < 0 || price > 999999999) {
                throw std::invalid_argument("金额无效");
            }
        }

const std::string& Course::getCourseNumber() const {
    return courseNumber_;
}
const std::string& Course::getCourseName() const {
    return courseName_;
}
const std::string& Course::getCoachId() const {
    return coachId_;
}
std::int64_t Course::getPrice() const {
    return coursePrice_;
}
//Setter
void Course::setCourseName(const std::string& name) {
    courseName_ = name;
}
void Course::setCoachId(const std::string& coachId) {
    coachId_ = coachId;
}
void Course::setCoursePrise(std::int64_t value) {
    if (value < 0 || value > 999999999) {
        throw std::invalid_argument("金额无效");
    }
    coursePrice_ = value;
}
std::int64_t Course::calculateTotal(int units) {
    if(units <= 0 || units > 10000) {
        throw std::invalid_argument("购买课时数无效");
    }
    return units * coursePrice_;
}
