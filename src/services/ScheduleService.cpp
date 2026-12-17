#include "ScheduleService.h"
#include "ServiceSupport.h"

using namespace service;

ScheduleService::ScheduleService(Database& db)
    : db_(db), schedules_(db), courses_(db), coaches_(db), venues_(db), bookings_(db) {}

void ScheduleService::validate(const Schedule& value, bool editing) {
    checkTime(value.getStarts());
    checkTime(value.getEnds());
    require(value.getStarts() < value.getEnds(), "结束时间必须晚于开始时间");
    require(courses_.findById(value.getCourseNum()).has_value(), "课程不存在");
    require(coaches_.findById(value.getCoachId()).has_value(), "教练不存在");
    auto venue = required(venues_.findById(value.getVenueId()), "场地不存在");
    require(value.getSeats() > 0 && value.getSeats() <= venue.getCapacity(), "排课人数超出允许范围");
    std::optional<std::int64_t> exclude;
    if (editing) exclude = value.getSessionId();
    require(!schedules_.hasConflict(value, exclude), "教练或场地时间冲突");
}

void ScheduleService::addSchedule(const Schedule& value) {
    Transaction tx(db_);
    validate(value, false);
    schedules_.insert(value);
    tx.commit();
}

void ScheduleService::updateSchedule(const Schedule& value) {
    Transaction tx(db_);
    auto old = getSchedule(value.getSessionId());
    validate(value, true);
    auto count = bookings_.countBySessionId(value.getSessionId());
    require(count <= value.getSeats(), "人数上限不能低于已预约人数");
    // 变更课程会影响已预约会员的课时归属.
    if (count > 0) {
        require(old.getCourseNum() == value.getCourseNum(), "已有预约, 不能更换课程");
        require(old.getStarts() == value.getStarts() && old.getEnds() == value.getEnds(),
                "已有预约, 不能变更上课时间");
    }
    schedules_.update(value);
    tx.commit();
}

void ScheduleService::deleteSchedule(std::int64_t sessionId) {
    Transaction tx(db_);
    getSchedule(sessionId);
    require(bookings_.countBySessionId(sessionId) == 0, "已有预约, 无法删除排课");
    schedules_.remove(sessionId);
    tx.commit();
}

Schedule ScheduleService::getSchedule(std::int64_t sessionId) {
    return required(schedules_.findById(sessionId), "排课不存在");
}

std::vector<Schedule> ScheduleService::getAllSchedules() {
    return schedules_.findAll();
}

std::vector<Schedule> ScheduleService::getCourseSchedules(const std::string& courseNumber) {
    return schedules_.findByCourseNumber(courseNumber);
}
