#include "DashboardService.h"

using namespace std;
using json = nlohmann::json;

json DashboardService::stats() {
    json stats = rows(
        "SELECT (SELECT count(*) FROM members) AS members,"
        "(SELECT count(*) FROM coaches) AS coaches,"
        "(SELECT count(*) FROM courses) AS courses,"
        "(SELECT count(*) FROM venues) AS venues,"
        "(SELECT ifnull(sum(balance),0)/100.0 FROM members) AS balance,"
        "(SELECT ifnull(sum(amount),0)/100.0 FROM recharges) AS recharged,"
        "(SELECT ifnull(sum(total),0)/100.0 FROM purchases) AS revenue,"
        "(SELECT count(*) FROM schedules WHERE date(starts)=date('now','localtime')) AS todaySessions,"
        "(SELECT count(*) FROM bookings JOIN schedules USING(sessionId) WHERE ends>" + NOW +
        " AND bookingId NOT IN (SELECT bookingId FROM attendance)) AS pendingBookings").at(0);
    stats["upcoming"] = rows(
        "SELECT s.sessionId,c.name AS courseName,h.name AS coachName,v.name AS venueName,starts,ends,"
        "(SELECT count(*) FROM bookings b WHERE b.sessionId=s.sessionId) AS booked,seats "
        "FROM schedules s JOIN courses c USING(courseNum) JOIN coaches h ON h.coachId=s.coachId "
        "JOIN venues v USING(venueId) WHERE ends>" + NOW + " ORDER BY starts LIMIT 6");
    stats["recentPurchases"] = rows(
        "SELECT p.created,m.name AS memberName,c.name AS courseName,units,total/100.0 AS total "
        "FROM purchases p JOIN members m USING(memberId) JOIN courses c USING(courseNum) "
        "ORDER BY purchaseId DESC LIMIT 6");
    // 按本机日期补齐最近七天，避免首页下载整份流水。
    stats["daily"] = rows(R"SQL(
        WITH RECURSIVE days(day) AS (
            SELECT date('now','localtime','-6 days')
            UNION ALL SELECT date(day,'+1 day') FROM days WHERE day < date('now','localtime')
        ), flows AS (
            SELECT date(created) AS day, total AS sales, 0 AS deposits
            FROM purchases WHERE created >= (SELECT min(day) FROM days)
            UNION ALL
            SELECT date(created), 0, amount
            FROM recharges WHERE created >= (SELECT min(day) FROM days)
        )
        SELECT days.day, coalesce(sum(sales),0)/100.0 AS sales,
               coalesce(sum(deposits),0)/100.0 AS deposits
        FROM days LEFT JOIN flows USING(day) GROUP BY days.day ORDER BY days.day
    )SQL");
    return stats;
}
