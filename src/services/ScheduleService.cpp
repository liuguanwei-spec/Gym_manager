#include "ScheduleService.h"

using namespace std;
using json = nlohmann::json;

json ScheduleService::list() {
    return rows("SELECT s.sessionId,s.courseNum,c.name AS courseName,s.coachId,h.name AS coachName,"
                "venueId,v.name AS venueName,starts,ends,seats,count(b.bookingId) AS booked,"
                "ends<=" + NOW + " AS ended "
                "FROM schedules s JOIN courses c ON c.courseNum=s.courseNum "
                "JOIN coaches h ON h.coachId=s.coachId JOIN venues v USING(venueId) "
                "LEFT JOIN bookings b USING(sessionId) GROUP BY s.sessionId ORDER BY starts DESC");
}

json ScheduleService::create(const json& body) {
    auto created = db.query(
        "INSERT INTO schedules(courseNum,coachId,venueId,starts,ends,seats) "
        "SELECT courseNum,coalesce(nullif(?2,''),coachId),?3,?4,?5,?6 FROM courses "
        "WHERE courseNum=?1 RETURNING sessionId",
        {text(body, "courseNum", "课程"), text(body, "coachId", "", true), text(body, "venueId", "场地"),
         timestamp(body, "starts", "开始时间"), timestamp(body, "ends", "结束时间"),
         number(body, "seats", "预约人数上限")});
    if (created.empty()) throw NotFound("课程不存在");
    return json{{"sessionId", stoll(created[0][0])}};
}

json ScheduleService::cancel(const string& key) {
    db.change("DELETE FROM schedules WHERE sessionId=?",
              {number(json{{"id", key}}, "id", "排课号")}, "排课不存在");
    return json{{"ok", true}};
}
