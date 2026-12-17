#pragma once

#include <cstdint>
#include <string>

class Schedule{
private:
    std::int64_t sessonId_;
    std::string courseNumber_;
    std::string coachId_;
    std::string venueId_;
    std::string start_;
    std::string end_;
    int seats_;

public:
    Schedule(const std::int64_t sessonId,
            const std::string courseNumber,
            const std::string coachId,
            const std::string venueId,
            const std::string start,
            const std::string end,
            int seats);
//Getter
    std::int64_t getSessionId() const;
    const std::string& getCourseNum() const;
    const std::string& getCoachId() const;
    const std::string& getVenueId() const;
    const std::string& getStarts() const;
    const std::string& getEnds() const;
    int getSeats() const;
//业务判断
    //判断时间重叠
    bool overLaps(const Schedule& other);
    //课程是否结束
    bool hasEnded(const std::string now);
    //场地是否已满
    bool isFull(int booked);
    //教练或场地冲突
    bool isConflict(const Schedule& other);
};
