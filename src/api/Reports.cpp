#include <algorithm>
#include "Reports.h"

namespace api {
Json Reports::members(const std::string& q) {
    auto result = Json::array();
    for (const auto& row : repo_.members()) {
        if (!q.empty() && std::none_of(row.begin(), row.end(), [&](const auto& value) {
            return value.find(q) != std::string::npos;
        })) continue;
        result.push_back(Json{
            {"memberId", row.at(0)},
            {"idCard", row.at(1)},
            {"name", row.at(2)},
            {"phone", row.at(3)},
            {"typeId", std::stoll(row.at(4))},
            {"balance", yuan(std::stoll(row.at(5)))},
            {"typeName", row.at(6)},
            {"percent", std::stoll(row.at(7))}
        });
    }
    return result;
}

Json Reports::memberTypes(const std::string& q, bool admin) {
    auto result = Json::array();
    for (const auto& row : repo_.memberTypes()) {
        if (!admin) {
            if (row[0].find(q) != std::string::npos || row[1].find(q) != std::string::npos)
                result.push_back(Json{{"typeId", std::stoll(row[0])}, {"name", row[1]}, {"percent", std::stoll(row[2])}});
            continue;
        }
        if (!q.empty() && std::none_of(row.begin(), row.end(), [&](const auto& value) {
            return value.find(q) != std::string::npos;
        })) continue;
        result.push_back(Json{
            {"typeId", std::stoll(row.at(0))},
            {"name", row.at(1)},
            {"percent", std::stoll(row.at(2))},
            {"memberCount", std::stoll(row.at(3))}
        });
    }
    return result;
}

Json Reports::coaches(const std::string& q, bool admin) {
    auto result = Json::array();
    for (const auto& row : repo_.coaches()) {
        // 访客搜索范围与返回字段一致, 防止通过搜索猜测身份证号或手机号.
        if (!admin) {
            if (row[0].find(q) != std::string::npos || row[2].find(q) != std::string::npos)
                result.push_back(Json{{"coachId", row[0]}, {"name", row[2]}, {"courseCount", std::stoll(row[4])}});
            continue;
        }
        if (!q.empty() && std::none_of(row.begin(), row.end(), [&](const auto& value) {
            return value.find(q) != std::string::npos;
        })) continue;
        result.push_back(Json{
            {"coachId", row.at(0)},
            {"idCard", row.at(1)},
            {"name", row.at(2)},
            {"phone", row.at(3)},
            {"courseCount", std::stoll(row.at(4))}
        });
    }
    return result;
}

Json Reports::venues(const std::string& q) {
    auto result = Json::array();
    for (const auto& row : repo_.venues()) {
        if (!q.empty() && std::none_of(row.begin(), row.end(), [&](const auto& value) {
            return value.find(q) != std::string::npos;
        })) continue;
        result.push_back(Json{
            {"venueId", row.at(0)},
            {"name", row.at(1)},
            {"capacity", std::stoll(row.at(2))}
        });
    }
    return result;
}

Json Reports::courses(const std::string& q) {
    auto result = Json::array();
    for (const auto& row : repo_.courses()) {
        if (!q.empty() && std::none_of(row.begin(), row.end(), [&](const auto& value) {
            return value.find(q) != std::string::npos;
        })) continue;
        result.push_back(Json{
            {"courseNum", row.at(0)},
            {"name", row.at(1)},
            {"coachId", row.at(2)},
            {"price", yuan(std::stoll(row.at(3)))},
            {"coachName", row.at(4)}
        });
    }
    return result;
}

Json Reports::recharges(const std::string& memberId) {
    auto result = Json::array();
    for (const auto& row : repo_.recharges(memberId)) {
        result.push_back(Json{
            {"rechargeId", std::stoll(row.at(0))},
            {"created", row.at(1)},
            {"memberId", row.at(2)},
            {"memberName", row.at(3)},
            {"amount", yuan(std::stoll(row.at(4)))}
        });
    }
    return result;
}

Json Reports::purchases(const std::string& memberId, bool dashboard) {
    auto result = Json::array();
    for (const auto& row : (dashboard ? repo_.recentPurchases() : repo_.purchases(memberId))) {
        result.push_back(Json{
            {"purchaseId", std::stoll(row.at(0))},
            {"created", row.at(1)},
            {"memberId", row.at(2)},
            {"memberName", row.at(3)},
            {"courseNum", row.at(4)},
            {"courseName", row.at(5)},
            {"price", yuan(std::stoll(row.at(6)))},
            {"units", std::stoll(row.at(7))},
            {"percent", std::stoll(row.at(8))},
            {"total", yuan(std::stoll(row.at(9)))}
        });
    }
    return result;
}

Json Reports::credits(const std::string& memberId) {
    auto result = Json::array();
    for (const auto& row : repo_.credits(memberId)) {
        result.push_back(Json{
            {"memberId", row.at(0)},
            {"memberName", row.at(1)},
            {"courseNum", row.at(2)},
            {"courseName", row.at(3)},
            {"purchased", std::stoll(row.at(4))},
            {"attended", std::stoll(row.at(5))},
            {"remaining", std::stoll(row.at(6))},
            {"reserved", std::stoll(row.at(7))},
            {"available", std::stoll(row.at(8))}
        });
    }
    return result;
}

Json Reports::schedules(bool dashboard) {
    auto result = Json::array();
    for (const auto& row : (dashboard ? repo_.upcoming() : repo_.schedules())) {
        result.push_back(Json{
            {"sessionId", std::stoll(row.at(0))},
            {"courseNum", row.at(1)},
            {"courseName", row.at(2)},
            {"coachId", row.at(3)},
            {"coachName", row.at(4)},
            {"venueId", row.at(5)},
            {"venueName", row.at(6)},
            {"starts", row.at(7)},
            {"ends", row.at(8)},
            {"seats", std::stoll(row.at(9))},
            {"booked", std::stoll(row.at(10))},
            {"ended", std::stoll(row.at(11))}
        });
    }
    return result;
}

Json Reports::bookings(const std::string& memberId) {
    auto result = Json::array();
    for (const auto& row : repo_.bookings(memberId)) {
        result.push_back(Json{
            {"bookingId", std::stoll(row.at(0))},
            {"memberId", row.at(1)},
            {"memberName", row.at(2)},
            {"sessionId", std::stoll(row.at(3))},
            {"courseName", row.at(4)},
            {"starts", row.at(5)},
            {"ends", row.at(6)},
            {"status", row.at(7)},
            {"checked", (row.at(8).empty() ? Json(nullptr) : Json(row.at(8)))},
            {"created", row.at(9)}
        });
    }
    return result;
}

Json Reports::stats() {
    auto result = Json::array();
    for (const auto& row : repo_.totals()) {
        result.push_back(Json{
            {"members", std::stoll(row.at(0))},
            {"coaches", std::stoll(row.at(1))},
            {"venues", std::stoll(row.at(2))},
            {"courses", std::stoll(row.at(3))},
            {"balance", yuan(std::stoll(row.at(4)))},
            {"recharged", yuan(std::stoll(row.at(5)))},
            {"revenue", yuan(std::stoll(row.at(6)))},
            {"todaySessions", std::stoll(row.at(7))},
            {"pendingBookings", std::stoll(row.at(8))}
        });
    }
    Json stats = result.at(0);
    stats["daily"] = daily();
    stats["upcoming"] = schedules(true);
    stats["recentPurchases"] = purchases("", true);
    return stats;
}

Json Reports::daily() {
    auto result = Json::array();
    for (const auto& row : repo_.daily()) {
        result.push_back(Json{
            {"day", row.at(0)},
            {"sales", yuan(std::stoll(row.at(1)))},
            {"deposits", yuan(std::stoll(row.at(2)))}
        });
    }
    return result;
}

} // namespace api
