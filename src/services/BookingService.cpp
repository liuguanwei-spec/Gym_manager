#include "BookingService.h"

using namespace std;
using json = nlohmann::json;

json BookingService::list(const string& memberId) {
    return rows("SELECT bookingId,memberId,m.name AS memberName,sessionId,c.name AS courseName,starts,ends,"
                "checked,CASE WHEN checked IS NOT NULL THEN '已签到' WHEN ends<=" + NOW +
                " THEN '未到课' ELSE '待签到' END AS status "
                "FROM bookings JOIN members m USING(memberId) JOIN schedules USING(sessionId) "
                "JOIN courses c USING(courseNum) LEFT JOIN attendance USING(bookingId) "
                "WHERE ?1='' OR memberId=?1 ORDER BY starts DESC", {memberId});
}

json BookingService::reserve(const json& body) {
    db.change("INSERT INTO bookings(memberId,sessionId) VALUES(?,?)",
              {text(body, "memberId", "会员卡号"), number(body, "sessionId", "排课号")});
    return json{{"ok", true}};
}

json BookingService::cancel(const string& key) {
    db.change("DELETE FROM bookings WHERE bookingId=? "
              "AND bookingId NOT IN (SELECT bookingId FROM attendance) "
              "AND sessionId IN (SELECT sessionId FROM schedules WHERE ends>" + NOW + ")",
              {key}, "无可取消的预约");
    return json{{"ok", true}};
}

json BookingService::checkIn(const string& key) {
    db.change("INSERT INTO attendance(bookingId) SELECT bookingId FROM bookings WHERE bookingId=?",
              {key}, "未找到预约");
    return json{{"ok", true}};
}
