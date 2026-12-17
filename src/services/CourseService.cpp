#include "CourseService.h"
#include "ServiceSupport.h"

using namespace service;

// 初始化教练, 场地, 课程和排课仓库.
CourseService::CourseService(Database& db)
    : db_(db), coaches_(db), venues_(db), courses_(db), schedules_(db) {}

// 检查教练工号, 身份证号, 姓名和手机号是否填写.
void CourseService::validate(const Coach& value) {
    checkText(value.getCoachId(), "教练编号不能为空");
    checkText(value.getId(), "身份编号不能为空");
    checkText(value.getName(), "教练姓名不能为空");
    checkText(value.getPhoneNumber(), "手机号不能为空");
}

// 校验并新增教练.
void CourseService::addCoach(const Coach& value) {
    validate(value);
    coaches_.insert(value);
}

// 更新已有教练的个人信息.
void CourseService::updateCoach(const Coach& value) {
    Transaction tx(db_);
    validate(value);
    getCoach(value.getCoachId());
    coaches_.update(value);
    tx.commit();
}

// 按工号删除教练.
void CourseService::deleteCoach(const std::string& id) {
    Transaction tx(db_);
    getCoach(id);
    coaches_.remove(id);
    tx.commit();
}

// 按工号查询教练信息.
Coach CourseService::getCoach(const std::string& id) {
    return required(coaches_.findById(id), "教练不存在");
}

// 查询所有教练.
std::vector<Coach> CourseService::getAllCoaches() {
    return coaches_.findAll();
}

// 检查场地编号和名称是否填写.
void CourseService::validate(const Venue& value) {
    checkText(value.getVenueId(), "场地编号不能为空");
    checkText(value.getVenueName(), "场地名称不能为空");
}

// 校验并新增场地.
void CourseService::addVenue(const Venue& value) {
    validate(value);
    venues_.insert(value);
}

// 更新场地信息, 确保新容量能容纳已有排课的预约上限.
void CourseService::updateVenue(const Venue& value) {
    Transaction tx(db_);
    validate(value);
    getVenue(value.getVenueId());
    require(!schedules_.exceedsCapacity(value.getVenueId(), value.getCapacity()),
            "已有排课人数上限超过新容量");
    venues_.update(value);
    tx.commit();
}

// 按场地编号删除场地.
void CourseService::deleteVenue(const std::string& id) {
    Transaction tx(db_);
    getVenue(id);
    venues_.remove(id);
    tx.commit();
}

// 按场地编号查询场地信息.
Venue CourseService::getVenue(const std::string& id) {
    return required(venues_.findById(id), "场地不存在");
}

// 查询所有场地.
std::vector<Venue> CourseService::getAllVenues() {
    return venues_.findAll();
}

// 检查课程编号, 名称及默认教练是否有效.
void CourseService::validate(const Course& value) {
    checkText(value.getCourseNumber(), "课程编号不能为空");
    checkText(value.getCourseName(), "课程名称不能为空");
    getCoach(value.getCoachId());
}

// 校验并新增课程.
void CourseService::addCourse(const Course& value) {
    validate(value);
    courses_.insert(value);
}

// 更新已有课程的名称, 默认教练和单价.
void CourseService::updateCourse(const Course& value) {
    Transaction tx(db_);
    validate(value);
    getCourse(value.getCourseNumber());
    courses_.update(value);
    tx.commit();
}

// 按课程编号删除课程.
void CourseService::deleteCourse(const std::string& id) {
    Transaction tx(db_);
    getCourse(id);
    courses_.remove(id);
    tx.commit();
}

// 按课程编号查询课程信息.
Course CourseService::getCourse(const std::string& id) {
    return required(courses_.findById(id), "课程不存在");
}

// 查询所有课程.
std::vector<Course> CourseService::getAllCourses() {
    return courses_.findAll();
}
