#include "database/Schema.h"
#include "services/AccountService.h"
#include "services/BookingService.h"
#include "services/CourseService.h"
#include "services/MemberService.h"
#include "services/PurchaseService.h"
#include "services/ScheduleService.h"
#include <cassert>
#include <iostream>
#include <stdexcept>

template<class Operation>
void expectFailure(Operation operation, const std::string& reason) {
    try {
        operation();
    } catch (const std::exception& error) {
        if (std::string(error.what()).find(reason) == std::string::npos) throw;
        return;
    }
    throw std::logic_error("应当拒绝操作: " + reason);
}

int main() {
    Database db(":memory:");
    Schema::initialize(db);
    MemberService members(db);
    CourseService catalog(db);
    AccountService account(db);
    PurchaseService purchases(db);
    ScheduleService schedules(db);
    BookingService bookings(db);

    const std::string now = "2026-12-16 08:00:00";
    const std::string start = "2026-12-16 09:00:00";
    const std::string end = "2026-12-16 10:00:00";
    const std::string later = "2026-12-16 11:00:00";
    members.addMemberType({1, "普通", 100});
    members.updateMemberType({1, "九折", 90});
    members.registerMember({"A", "甲", "111", "M1", 1});
    members.registerMember({"B", "乙", "222", "M2", 1});
    expectFailure([&]{ members.registerMember({"X", "丙", "111", "M3", 1}); }, "手机号");
    expectFailure([&]{ members.registerMember({"X", "丙", "333", "M3", 2}); }, "会员类型");
    auto profile = members.getMember("M1");
    profile.setName("甲改");
    members.updateMember(profile);
    assert(members.getMember("M1").getName() == "甲改");

    catalog.addCoach({"C1", "教练1", "444", "C"});
    catalog.addCoach({"C2", "教练2", "555", "D"});
    catalog.addVenue({"V", "一号厅", 2});
    catalog.addVenue({"W", "二号厅", 2});
    catalog.addCourse({"K", "瑜伽", "C", 105});
    account.recharge({1, "M1", 1000, now});
    account.recharge({2, "M2", 1000, now});
    // 重复流水号在余额变更后触发约束, 必须回滚余额.
    expectFailure([&]{ account.recharge({1, "M1", 100, now}); }, "UNIQUE");
    expectFailure([&]{ members.updateMember(profile); }, "余额");
    assert(account.getBalance("M1") == 1000 && account.getRechargeRecords("M1").size() == 1);
    expectFailure([&]{ purchases.purchaseCourse(1, "M1", "K", 20, now); }, "余额不足");
    auto order = purchases.purchaseCourse(1, "M1", "K", 1, now);
    assert(order.getTotal() == 95 && order.getPercent() == 90);
    expectFailure([&]{ purchases.purchaseCourse(1, "M1", "K", 1, now); }, "UNIQUE");
    assert(account.getBalance("M1") == 905 && account.getConsumptionRecords("M1").size() == 1);

    schedules.addSchedule({1, "K", "C", "V", start, end, 1});
    schedules.addSchedule({2, "K", "C", "V", end, later, 2});
    expectFailure([&]{ schedules.addSchedule({3, "K", "C", "W", start, end, 1}); }, "冲突");
    expectFailure([&]{ schedules.addSchedule({3, "K", "D", "V", start, end, 1}); }, "冲突");
    expectFailure([&]{ schedules.addSchedule({3, "K", "D", "W", start, end, 3}); }, "人数");
    expectFailure([&]{ schedules.addSchedule({3, "K", "D", "W", "2026-02-30 10:00:00", end, 1}); }, "无效");
    expectFailure([&]{ catalog.updateVenue({"V", "一号厅", 1}); }, "容量");
    schedules.updateSchedule({1, "K", "C", "V", start, end, 1});

    expectFailure([&]{ bookings.book({10, "M2", 1, now}); }, "课时不足");
    purchases.purchaseCourse(2, "M2", "K", 1, now);
    bookings.book({10, "M1", 1, now});
    expectFailure([&]{ bookings.book({11, "M1", 1, now}); }, "已预约");
    expectFailure([&]{ bookings.book({11, "M2", 1, now}); }, "已满");
    expectFailure([&]{ bookings.book({11, "M1", 2, now}); }, "课时不足");
    bookings.cancelBooking(10, now);
    bookings.book({11, "M1", 1, now});
    assert(purchases.remainingUnits("M1", "K") == 1);
    expectFailure([&]{ bookings.checkIn({11, now}); }, "上课期间");
    expectFailure([&]{ bookings.checkIn({11, end}); }, "上课期间");
    bookings.checkIn({11, start});
    expectFailure([&]{ bookings.checkIn({11, start}); }, "重复签到");
    expectFailure([&]{ bookings.cancelBooking(11, start); }, "已签到");
    assert(purchases.remainingUnits("M1", "K") == 0);
    assert(bookings.getAttendanceRecords("M1").size() == 1);
    assert(sqlite3_get_autocommit(db.getConnection()));
    std::cout << "Service 业务流程测试通过\n";
}
