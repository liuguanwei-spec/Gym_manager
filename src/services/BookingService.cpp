#include "BookingService.h"
#include "ServiceSupport.h"

using namespace service;

// 初始化预约和签到所需的仓库.
BookingService::BookingService(Database& db)
    : db_(db), members_(db), schedules_(db), bookings_(db), attendance_(db), purchases_(db) {}

// 检查开课时间, 重复预约, 余位和可用课时后创建预约.
void BookingService::book(const Booking& booking) {
    const auto& member = booking.getMemberId();
    const auto& now = booking.getCreated();
    auto id = booking.getSessionId();
    checkTime(now);
    Transaction tx(db_);
    auto session = required(schedules_.findById(id), "排课不存在");
    require(members_.findById(member).has_value(), "会员不存在");
    require(now < session.getStarts(), "课程已开始, 不能预约");
    require(!bookings_.exists(member, id), "该场次已预约");
    require(bookings_.countBySessionId(id) < session.getSeats(), "预约人数已满");

    // 未结束的预约占用可预约名额, 实际课时在签到后核销.
    const auto& course = session.getCourseNum();
    auto pending = bookings_.countPending(member, course, now);
    require(purchases_.remainingUnits(member, course) > pending, "可预约课时不足");
    bookings_.insert(booking);
    tx.commit();
}

// 在开课前取消尚未签到的预约.
void BookingService::cancelBooking(std::int64_t bookingId, const std::string& now) {
    checkTime(now);
    Transaction tx(db_);
    auto booking = getBooking(bookingId);
    require(!attendance_.findById(bookingId), "已签到, 无法取消");
    auto session = required(schedules_.findById(booking.getSessionId()), "排课不存在");
    require(now >= booking.getCreated() && now < session.getStarts(), "不在可取消时段内");
    bookings_.remove(bookingId);
    tx.commit();
}

// 在上课期间验证预约并记录签到, 核销一个课时.
void BookingService::checkIn(const Attendance& record) {
    checkTime(record.getChecked());
    Transaction tx(db_);
    auto booking = getBooking(record.getBookingId());
    require(!attendance_.findById(record.getBookingId()), "不能重复签到");
    auto session = required(schedules_.findById(booking.getSessionId()), "排课不存在");
    require(record.getChecked() >= session.getStarts() && record.getChecked() < session.getEnds(),
            "请在上课期间签到");
    require(purchases_.remainingUnits(booking.getMemberId(), session.getCourseNum()) > 0,
            "剩余课时不足");
    // remainingUnits 已统计签到次数, 这里只写一条签到记录.
    attendance_.insert(record);
    tx.commit();
}

// 按预约编号查询预约详情.
Booking BookingService::getBooking(std::int64_t bookingId) {
    return required(bookings_.findById(bookingId), "预约不存在");
}

// 查询指定会员的所有预约.
std::vector<Booking> BookingService::getMemberBookings(const std::string& memberId) {
    return bookings_.findByMemberId(memberId);
}

// 查询指定排课场次的所有预约.
std::vector<Booking> BookingService::getSessionBookings(std::int64_t sessionId) {
    return bookings_.findBySessionId(sessionId);
}

// 查询指定会员的签到记录.
std::vector<Attendance> BookingService::getAttendanceRecords(const std::string& memberId) {
    return attendance_.findByMemberId(memberId);
}
