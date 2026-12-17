#include "Schedule.h"

Schedule::Schedule(const std::int64_t sessonId,
                    const std::string courseNumber,
                    const std::string coachId,
                    const std::string venueId,
                    const std::string start,
                    const std::string end,
                    int seats)
    
                    :sessonId_(sessonId),
                    courseNumber_(courseNumber),
                    coachId_(coachId),
                    venueId_(venueId),
                    start_(start),
                    end_(end),
                    seats_(seats)
                    {
                        if (seats < 0) {
                            throw std::invalid_argument("人数不能小于0");
                        }
                    }
//Getter
std::int64_t Schedule::getSessionId() const{
    return sessonId_;
}
const std::string& Schedule::getCourseNum() const{
    return courseNumber_;
}
const std::string& Schedule::getCoachId() const{
    return coachId_;
}
const std::string& Schedule::getVenueId() const{
    return venueId_;
}
const std::string& Schedule::getStarts() const{
    return start_;
}
const std::string& Schedule::getEnds() const{
    return end_;
}
int Schedule::Schedule::getSeats() const{
    return seats_;
}
//业务判断

//判断时间重叠
bool Schedule::overLaps(const Schedule& other){
    return start_ < other.end_ && end_ > other.start_;
}
//课程是否结束
bool Schedule::hasEnded(const std::string now){
    return now >= end_;
}
//场地是否已满
bool Schedule::isFull(int booked){
    return booked >= seats_;
}
//教练或场地冲突
bool Schedule::isConflict(const Schedule& other){
    return overLaps(other) && (coachId_ == other.coachId_ || venueId_ == other.venueId_);
}