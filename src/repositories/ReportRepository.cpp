#include "ReportRepository.h"

Database::Result ReportRepository::members() {
    return db_.query(R"(
        SELECT m.member_id,m.id,m.name,m.phone_number,m.type_id,m.balance,t.type_name,t.percent
        FROM member m JOIN member_type t USING(type_id) ORDER BY m.rowid DESC
    )");
}

Database::Result ReportRepository::memberTypes() {
    return db_.query(R"(
        SELECT t.type_id,t.type_name,t.percent,COUNT(m.member_id)
        FROM member_type t LEFT JOIN member m USING(type_id) GROUP BY t.type_id ORDER BY t.type_id
    )");
}

Database::Result ReportRepository::coaches() {
    return db_.query(R"(
        SELECT c.coach_id,c.id,c.name,c.phone_number,COUNT(k.course_number)
        FROM coach c LEFT JOIN course k USING(coach_id) GROUP BY c.coach_id ORDER BY c.coach_id
    )");
}

Database::Result ReportRepository::venues() {
    return db_.query(R"(
        SELECT venue_id,venue_name,capacity FROM venue ORDER BY venue_id
    )");
}

Database::Result ReportRepository::courses() {
    return db_.query(R"(
        SELECT c.course_number,c.course_name,c.coach_id,c.course_price,h.name
        FROM course c JOIN coach h USING(coach_id) ORDER BY c.course_number
    )");
}

Database::Result ReportRepository::recharges(const std::string& memberId) {
    const auto filter = memberId.empty() ? "1" : "m.member_id = " + db_.quote(memberId);
    return db_.query(R"(
        SELECT r.recharge_id,r.create_time,m.member_id,m.name,r.amount
        FROM recharge r JOIN member m USING(member_id)
        WHERE )" + filter + R"( ORDER BY r.create_time DESC,r.recharge_id DESC
    )");
}

Database::Result ReportRepository::purchases(const std::string& memberId) {
    const auto filter = memberId.empty() ? "1" : "m.member_id = " + db_.quote(memberId);
    return db_.query(R"(
        SELECT p.purchase_id,p.create_time,m.member_id,m.name,c.course_number,c.course_name,
               p.price,p.units,p.percent,p.total
        FROM purchase p JOIN member m USING(member_id) JOIN course c USING(course_number)
        WHERE )" + filter + R"( ORDER BY p.create_time DESC,p.purchase_id DESC
    )");
}

Database::Result ReportRepository::credits(const std::string& memberId) {
    const auto filter = memberId.empty() ? "1" : "m.member_id = " + db_.quote(memberId);
    return db_.query(R"(
        WITH bought AS (
            SELECT member_id,course_number,SUM(units) AS units FROM purchase GROUP BY member_id,course_number
        ), used AS (
            SELECT b.member_id,s.course_number,COUNT(a.booking_id) AS attended,
                   SUM(a.booking_id IS NULL AND s.end_time > datetime('now','localtime')) AS reserved
            FROM booking b JOIN schedule s USING(session_id) LEFT JOIN attendance a USING(booking_id)
            GROUP BY b.member_id,s.course_number
        )
        SELECT m.member_id,m.name,c.course_number,c.course_name,p.units,
               COALESCE(u.attended,0),p.units-COALESCE(u.attended,0),COALESCE(u.reserved,0),
               p.units-COALESCE(u.attended,0)-COALESCE(u.reserved,0)
        FROM bought p JOIN member m USING(member_id) JOIN course c USING(course_number)
        LEFT JOIN used u USING(member_id,course_number)
        WHERE )" + filter + R"( ORDER BY m.member_id,c.course_number
    )");
}

Database::Result ReportRepository::schedules() {
    return db_.query(R"(
        SELECT s.session_id,c.course_number,c.course_name,h.coach_id,h.name,v.venue_id,v.venue_name,
               s.start_time,s.end_time,s.seats,COUNT(b.booking_id),s.end_time <= datetime('now','localtime')
        FROM schedule s JOIN course c USING(course_number) JOIN coach h ON h.coach_id=s.coach_id
        JOIN venue v USING(venue_id) LEFT JOIN booking b USING(session_id)
        GROUP BY s.session_id ORDER BY s.start_time,s.session_id
    )");
}

Database::Result ReportRepository::bookings(const std::string& memberId) {
    const auto filter = memberId.empty() ? "1" : "m.member_id = " + db_.quote(memberId);
    return db_.query(R"(
        SELECT b.booking_id,m.member_id,m.name,s.session_id,c.course_name,s.start_time,s.end_time,
               CASE WHEN a.booking_id IS NOT NULL THEN '已签到'
                    WHEN s.end_time <= datetime('now','localtime') THEN '未到课' ELSE '待签到' END,
               COALESCE(a.checked,''),b.created
        FROM booking b JOIN member m USING(member_id) JOIN schedule s USING(session_id)
        JOIN course c USING(course_number) LEFT JOIN attendance a USING(booking_id)
        WHERE )" + filter + R"( ORDER BY b.created DESC,b.booking_id DESC
    )");
}

Database::Result ReportRepository::totals() {
    return db_.query(R"(
        SELECT (SELECT COUNT(*) FROM member),(SELECT COUNT(*) FROM coach),
               (SELECT COUNT(*) FROM venue),(SELECT COUNT(*) FROM course),
               (SELECT COALESCE(SUM(balance),0) FROM member),
               (SELECT COALESCE(SUM(amount),0) FROM recharge),
               (SELECT COALESCE(SUM(total),0) FROM purchase),
               (SELECT COUNT(*) FROM schedule WHERE date(start_time)=date('now','localtime')),
               (SELECT COUNT(*) FROM booking JOIN schedule USING(session_id)
                LEFT JOIN attendance a USING(booking_id)
                WHERE a.booking_id IS NULL AND end_time > datetime('now','localtime'))
    )");
}

Database::Result ReportRepository::daily() {
    return db_.query(R"(
        WITH RECURSIVE days(day) AS (
            SELECT date('now','localtime','-6 days')
            UNION ALL SELECT date(day,'+1 day') FROM days WHERE day < date('now','localtime')
        )
        SELECT day,(SELECT COALESCE(SUM(total),0) FROM purchase WHERE date(create_time)=day),
                   (SELECT COALESCE(SUM(amount),0) FROM recharge WHERE date(create_time)=day)
        FROM days ORDER BY day
    )");
}

Database::Result ReportRepository::upcoming() {
    return db_.query(R"(
        SELECT s.session_id,c.course_number,c.course_name,h.coach_id,h.name,v.venue_id,v.venue_name,
               s.start_time,s.end_time,s.seats,COUNT(b.booking_id),s.end_time <= datetime('now','localtime')
        FROM schedule s JOIN course c USING(course_number) JOIN coach h ON h.coach_id=s.coach_id
        JOIN venue v USING(venue_id) LEFT JOIN booking b USING(session_id)
        WHERE s.start_time >= datetime('now','localtime')
        GROUP BY s.session_id ORDER BY s.start_time,s.session_id LIMIT 5
    )");
}

Database::Result ReportRepository::recentPurchases() {
    return db_.query(R"(
        SELECT p.purchase_id,p.create_time,m.member_id,m.name,c.course_number,c.course_name,
               p.price,p.units,p.percent,p.total
        FROM purchase p JOIN member m USING(member_id) JOIN course c USING(course_number)
        ORDER BY p.create_time DESC,p.purchase_id DESC LIMIT 5
    )");
}
