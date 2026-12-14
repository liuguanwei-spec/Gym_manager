#include "CourseService.h"

using namespace std;
using json = nlohmann::json;

const Service::Directory CourseService::courses{
    "courses", "courseNum",
    "SELECT courseNum,c.name,coachId,h.name AS coachName,price/100.0 AS price "
    "FROM courses c JOIN coaches h USING(coachId)",
    "courseNum,c.name,coachId,h.name", "courseNum"
};

json CourseService::listCourses(const string& keyword) {
    return search(courses, keyword);
}

json CourseService::removeCourse(const string& key) {
    return remove(courses, key);
}

const Service::Directory CourseService::coaches{
    "coaches", "coachId",
    "SELECT coachId,id AS idCard,name,phone,"
    "(SELECT count(*) FROM courses c WHERE c.coachId=coaches.coachId) AS courseCount FROM coaches",
    "coachId,name,phone,id", "coachId"
};

json CourseService::listCoaches(const string& keyword) {
    return search(coaches, keyword);
}

json CourseService::removeCoach(const string& key) {
    return remove(coaches, key);
}

const Service::Directory CourseService::venues{
    "venues", "venueId",
    "SELECT venueId,name,capacity FROM venues", "venueId,name", "venueId"
};

json CourseService::listVenues(const string& keyword) {
    return search(venues, keyword);
}

json CourseService::removeVenue(const string& key) {
    return remove(venues, key);
}

json CourseService::createCourse(const json& body) {
    db.change("INSERT INTO courses(name,coachId,price,courseNum) VALUES(?,?,?,?)",
              {text(body, "name", "课程名称"), text(body, "coachId", "默认教练"),
               money(body, "price", "每课时单价"), text(body, "courseNum", "课程号")});
    return json{{"ok", true}};
}

json CourseService::updateCourse(const string& key, const json& body) {
    require(courses, key);
    db.change("UPDATE courses SET name=coalesce(nullif(?,''),name),coachId=coalesce(nullif(?,''),coachId),"
              "price=coalesce(nullif(?,''),price) WHERE courseNum=?",
              {text(body, "name", "", true), text(body, "coachId", "", true),
               money(body, "price", "每课时单价", false, true), key});
    return json{{"ok", true}};
}

json CourseService::createCoach(const json& body) {
    db.change("INSERT INTO coaches(id,name,phone,coachId) VALUES(?,?,?,?)",
              {text(body, "idCard", "身份证号"), text(body, "name", "姓名"),
               text(body, "phone", "电话"), text(body, "coachId", "工号")});
    return json{{"ok", true}};
}

json CourseService::updateCoach(const string& key, const json& body) {
    require(coaches, key);
    db.change("UPDATE coaches SET id=coalesce(nullif(?,''),id),name=coalesce(nullif(?,''),name),"
              "phone=coalesce(nullif(?,''),phone) WHERE coachId=?",
              {text(body, "idCard", "", true), text(body, "name", "", true), text(body, "phone", "", true), key});
    return json{{"ok", true}};
}

json CourseService::createVenue(const json& body) {
    db.change("INSERT INTO venues(name,capacity,venueId) VALUES(?,?,?)",
              {text(body, "name", "场地名称"), number(body, "capacity", "容量"), text(body, "venueId", "场地号")});
    return json{{"ok", true}};
}

json CourseService::updateVenue(const string& key, const json& body) {
    require(venues, key);
    db.change("UPDATE venues SET name=coalesce(nullif(?,''),name),"
              "capacity=coalesce(nullif(?,''),capacity) WHERE venueId=?",
              {text(body, "name", "", true), number(body, "capacity", "容量", true), key});
    return json{{"ok", true}};
}
