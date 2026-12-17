#include "CourseService.h"
#include "ServiceSupport.h"

using namespace service;

CourseService::CourseService(Database& db)
    : db_(db), coaches_(db), venues_(db), courses_(db), schedules_(db) {}

void CourseService::validate(const Coach& value) {
    checkText(value.getCoachId(), "教练编号不能为空");
    checkText(value.getId(), "身份编号不能为空");
    checkText(value.getName(), "教练姓名不能为空");
    checkText(value.getPhoneNumber(), "手机号不能为空");
}

void CourseService::addCoach(const Coach& value) {
    validate(value);
    coaches_.insert(value);
}

void CourseService::updateCoach(const Coach& value) {
    Transaction tx(db_);
    validate(value);
    getCoach(value.getCoachId());
    coaches_.update(value);
    tx.commit();
}

void CourseService::deleteCoach(const std::string& id) {
    Transaction tx(db_);
    getCoach(id);
    coaches_.remove(id);
    tx.commit();
}

Coach CourseService::getCoach(const std::string& id) {
    return required(coaches_.findById(id), "教练不存在");
}

std::vector<Coach> CourseService::getAllCoaches() {
    return coaches_.findAll();
}

void CourseService::validate(const Venue& value) {
    checkText(value.getVenueId(), "场地编号不能为空");
    checkText(value.getVenueName(), "场地名称不能为空");
}

void CourseService::addVenue(const Venue& value) {
    validate(value);
    venues_.insert(value);
}

void CourseService::updateVenue(const Venue& value) {
    Transaction tx(db_);
    validate(value);
    getVenue(value.getVenueId());
    require(!schedules_.exceedsCapacity(value.getVenueId(), value.getCapacity()),
            "已有排课人数上限超过新容量");
    venues_.update(value);
    tx.commit();
}

void CourseService::deleteVenue(const std::string& id) {
    Transaction tx(db_);
    getVenue(id);
    venues_.remove(id);
    tx.commit();
}

Venue CourseService::getVenue(const std::string& id) {
    return required(venues_.findById(id), "场地不存在");
}

std::vector<Venue> CourseService::getAllVenues() {
    return venues_.findAll();
}

void CourseService::validate(const Course& value) {
    checkText(value.getCourseNumber(), "课程编号不能为空");
    checkText(value.getCourseName(), "课程名称不能为空");
    getCoach(value.getCoachId());
}

void CourseService::addCourse(const Course& value) {
    validate(value);
    courses_.insert(value);
}

void CourseService::updateCourse(const Course& value) {
    Transaction tx(db_);
    validate(value);
    getCourse(value.getCourseNumber());
    courses_.update(value);
    tx.commit();
}

void CourseService::deleteCourse(const std::string& id) {
    Transaction tx(db_);
    getCourse(id);
    courses_.remove(id);
    tx.commit();
}

Course CourseService::getCourse(const std::string& id) {
    return required(courses_.findById(id), "课程不存在");
}

std::vector<Course> CourseService::getAllCourses() {
    return courses_.findAll();
}
