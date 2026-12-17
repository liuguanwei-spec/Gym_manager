#include "database/Schema.h"
#include "repositories/MemberTypeRepository.h"
#include "repositories/MemberRepository.h"
#include "repositories/CoachRepository.h"
#include "repositories/VenueRepository.h"
#include "repositories/CourseRepository.h"
#include "repositories/RechargeRepository.h"
#include "repositories/PurchaseRepository.h"
#include "repositories/ScheduleRepository.h"
#include "repositories/BookingRepository.h"
#include "repositories/AttendanceRepository.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

template<class Operation>
void expectConstraint(Database& db, Operation operation) {
    try {
        operation();
    } catch (const std::runtime_error&) {
        assert(sqlite3_errcode(db.getConnection()) == SQLITE_CONSTRAINT);
        return;
    }
    throw std::logic_error("预期的数据库约束未生效");
}

int main() {
    Database db(":memory:");
    Schema::initialize(db);

    // 文本中的引号和分号只能作为数据保存. 空字符串与 SQL NULL 分开处理.
    const std::string label = "O'Neil; 一号厅";
    auto rows = db.query("SELECT " + db.quote(label) + ", '', 5000000000");
    assert(rows.size() == 1 && rows[0].size() == 3);
    assert(rows[0][0] == label && rows[0][1].empty() && rows[0][2] == "5000000000");
    try {
        db.query("SELECT NULL");
        assert(false);
    } catch (const std::runtime_error&) {
        assert(db.query("SELECT COALESCE(NULL, '默认')").at(0).at(0) == "默认");
    }
    try {
        db.quote(std::string("a\0b", 3));
        assert(false);
    } catch (const std::invalid_argument&) {
        // 拒绝包含空字符的文本, 避免把不同的编号截断为同一个值.
    }

    MemberTypeRepository membertype(db);
    MemberRepository member(db);
    CoachRepository coach(db);
    VenueRepository venue(db);
    CourseRepository course(db);
    RechargeRepository recharge(db);
    PurchaseRepository purchase(db);
    ScheduleRepository schedule(db);
    BookingRepository booking(db);
    AttendanceRepository attendance(db);

    membertype.insert({1, "普通", 100});
    member.insert({"ID1", "张三", "111", "M", 1});
    auto person = member.findByPhone("111").value();
    assert(person.getId() == "ID1" && person.getMemberId() == "M");
    person.setName("O'Neil");
    member.update(person);
    assert(member.findById("M").value().getName() == "O'Neil");
    assert(!member.findById("' OR 1=1 --"));

    coach.insert({"ID2", "教练", "222", "C"});
    coach.update({"ID2", "王教练", "333", "C"});
    assert(coach.findByPhone("333").value().getCoachId() == "C");
    assert(coach.findById("C").value().getName() == "王教练");
    venue.insert({"V", "一号厅", 5});
    auto room = venue.findById("V").value();
    room.setCapacity(10);
    venue.update(room);
    assert(venue.findById("V").value().getCapacity() == 10);
    course.insert({"K", "瑜伽", "C", 100});
    course.update({"K", "瑜伽", "C", 200});
    assert(course.findByCoachId("C").size() == 1);
    assert(course.findById("K").value().getPrice() == 200);

    // 验证 64 位金额和编号, 以及同一连接上的跨表回滚.
    constexpr std::int64_t id = 5000000000LL;
    const std::string start = "2026-12-16 09:00:00";
    const std::string end = "2026-12-16 10:00:00";
    db.beginTransaction();
    recharge.insert({id, "M", id, start});
    bool changed = member.adjustBalance("M", id);
    assert(changed && member.findById("M").value().getBalance() == id);
    db.rollback();
    assert(!recharge.findById(id) && member.findById("M").value().getBalance() == 0);
    recharge.insert({id, "M", id, start});
    recharge.update({id, "M", 1000, start});
    assert(recharge.findByMemberId("M").at(0).getAmount() == 1000);
    changed = member.adjustBalance("M", 1000);
    assert(changed);
    changed = member.adjustBalance("M", -1001);
    assert(!changed && member.findById("M").value().getBalance() == 1000);
    changed = member.adjustBalance("M", -400);
    assert(changed && member.findById("M").value().getBalance() == 600);
    purchase.insert({id, "M", "K", start, 1, 200, 100, 200});
    purchase.update({id, "M", "K", start, 2, 200, 100, 400});
    assert(purchase.findById(id).value().getTotal() == 400);
    assert(purchase.findByMemberId("M").size() == 1);

    Schedule session(id, "K", "C", "V", start, end, 5);
    schedule.insert(session);
    schedule.update({id, "K", "C", "V", start, end, 6});
    assert(schedule.findById(id).value().getSeats() == 6);
    assert(schedule.findByCourseNumber("K").size() == 1);
    assert(!schedule.hasConflict(session, id));
    assert(schedule.hasConflict({2, "K", "C", "V2", start, end, 1}));
    assert(schedule.hasConflict({2, "K", "C2", "V", start, end, 1}));
    assert(!schedule.hasConflict({2, "K", "C", "V", end, "2026-12-16 11:00:00", 1}));

    booking.insert({id, "M", id, start});
    booking.update({id, "M", id, end});
    assert(booking.findById(id).value().getCreated() == end);
    assert(booking.exists("M", id) && booking.countBySessionId(id) == 1);
    assert(booking.findBySessionId(id).size() == 1 && booking.findByMemberId("M").size() == 1);
    expectConstraint(db, [&]{ booking.insert({2, "M", id, start}); });
    assert(purchase.remainingUnits("M", "K") == 2);
    attendance.insert({id, start});
    attendance.update({id, end});
    assert(attendance.findById(id).value().getChecked() == end);
    assert(attendance.findByMemberId("M").size() == 1);
    expectConstraint(db, [&]{ attendance.insert({id, end}); });
    expectConstraint(db, [&]{ booking.remove(id); });
    assert(purchase.remainingUnits("M", "K") == 1);
    assert(purchase.remainingUnits("M", "K2") == 0);

    // 按外键依赖的逆序清理测试数据.
    assert(attendance.findAll().size() == 1);
    attendance.remove(id);
    assert(attendance.findAll().empty());
    assert(booking.findAll().size() == 1);
    booking.remove(id);
    assert(booking.findAll().empty());
    assert(schedule.findAll().size() == 1);
    schedule.remove(id);
    assert(schedule.findAll().empty());
    assert(purchase.findAll().size() == 1);
    purchase.remove(id);
    assert(purchase.findAll().empty());
    assert(recharge.findAll().size() == 1);
    recharge.remove(id);
    assert(recharge.findAll().empty());
    assert(course.findAll().size() == 1);
    course.remove("K");
    assert(course.findAll().empty());
    assert(venue.findAll().size() == 1);
    venue.remove("V");
    assert(venue.findAll().empty());
    assert(coach.findAll().size() == 1);
    coach.remove("C");
    assert(coach.findAll().empty());
    assert(member.findAll().size() == 1);
    member.remove("M");
    assert(member.findAll().empty());
    assert(sqlite3_next_stmt(db.getConnection(), nullptr) == nullptr);
    std::cout << "全部 Repository 集成测试通过\n";
}
