#include "services/AccountService.h"
#include "services/BookingService.h"
#include "services/CourseService.h"
#include "services/DashboardService.h"
#include "services/MemberService.h"
#include "services/ScheduleService.h"
#include <iostream>
#include <stdexcept>

using nlohmann::json;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Action>
void expectError(Action action, const std::string& expected) {
    try {
        action();
    } catch (const std::runtime_error& e) {
        if (std::string(e.what()).find(expected) != std::string::npos) return;
        throw;
    }
    throw std::runtime_error("未触发预期错误：" + expected);
}

int main() try {
    GymDatabase db(":memory:");
    MemberService members(db);
    CourseService courses(db);
    AccountService accounts(db);
    ScheduleService schedules(db);
    BookingService bookings(db);
    DashboardService dashboard(db);

    // 模拟初始充值写入失败，验证注册事务没有留下半条记录。
    db.query("CREATE TRIGGER reject_initial BEFORE INSERT ON recharges "
             "BEGIN SELECT raise(ABORT,'充值失败'); END");
    json profile{{"typeId", 2}, {"name", "小李"}, {"phone", "123"}, {"idCard", "M1"}, {"initial", 10}};
    expectError([&] { members.registerMember(profile); }, "充值失败");
    check(members.listMembers("").empty(), "注册失败后未回滚");
    db.query("DROP TRIGGER reject_initial");
    std::string card = members.registerMember(profile).at("memberId");
    courses.createCoach({{"coachId","H"}, {"name","张教练"}, {"phone","456"}, {"idCard","H1"}});
    courses.createVenue({{"venueId","V"}, {"name","一号厅"}, {"capacity",5}});
    courses.createCourse({{"courseNum","C"}, {"name","瑜伽"}, {"coachId","H"}, {"price","12.35"}});
    json order{{"memberId",card}, {"courseNum","C"}, {"units",1}};
    expectError([&] { accounts.purchase(order); }, "余额不足");
    check(accounts.purchases(card).empty(), "失败订单写入了流水");
    check(accounts.recharge(card, {{"amount",10}}).at("balance") == 20, "充值余额错误");
    auto payment = accounts.purchase(order);
    check(payment.at("paid") == 11.12 && payment.at("balance") == 8.88, "折扣或余额错误");

    auto times = db.query("SELECT strftime('%Y-%m-%d %H:%M','now','localtime','-15 minutes'),"
                          "strftime('%Y-%m-%d %H:%M','now','localtime','+45 minutes')").at(0);
    auto session = schedules.create({{"courseNum","C"}, {"venueId","V"}, {"starts",times[0]},
                                     {"ends",times[1]}, {"seats",1}});
    bookings.reserve({{"memberId",card}, {"sessionId",session.at("sessionId")}});
    check(accounts.credits(card).at(0).at("reserved") == 1, "预约未占用课时");
    auto key = bookings.list(card).at(0).at("bookingId").dump();
    bookings.checkIn(key);
    expectError([&] { bookings.checkIn(key); }, "重复核销");
    check(accounts.credits(card).at(0).at("remaining") == 0, "签到未核销");
    check(dashboard.stats().at("revenue") == 11.12, "统计错误");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
