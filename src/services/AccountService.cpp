#include "AccountService.h"

using namespace std;
using json = nlohmann::json;

double AccountService::balance(const string& card) {
    const auto result = db.query("SELECT balance FROM members WHERE memberId=?", {card});
    if (result.empty()) throw NotFound("编号不存在");
    return stoll(result.front().front()) / 100.0;
}

json AccountService::recharge(const string& key, const json& body) {
    if (db.query("SELECT 1 FROM members WHERE memberId=?", {key}).empty())
        throw NotFound("编号不存在");
    db.change("INSERT INTO recharges(memberId,amount) VALUES(?,?)", {key, money(body, "amount", "充值金额")});
    return json{{"balance", balance(key)}};
}

json AccountService::purchase(const json& body) {
    auto card = text(body, "memberId", "会员卡号");
    auto paid = db.query(
        "INSERT INTO purchases(memberId,courseNum,units,price,percent) "
        "SELECT memberId,courseNum,?3,price,percent FROM members JOIN member_types USING(typeId) "
        "CROSS JOIN courses WHERE memberId=?1 AND courseNum=?2 RETURNING total",
        {card, text(body, "courseNum", "课程号"), number(body, "units", "购买课时数")});
    if (paid.empty()) throw NotFound("会员或课程不存在");
    return json{{"paid", stoll(paid[0][0]) / 100.0}, {"balance", balance(card)}};
}

json AccountService::purchases(const string& memberId) {
    return rows("SELECT purchaseId,created,memberId,m.name AS memberName,courseNum,c.name AS courseName,"
                "units,p.price/100.0 AS price,p.percent,total/100.0 AS total "
                "FROM purchases p JOIN members m USING(memberId) JOIN courses c USING(courseNum) "
                "WHERE ?1='' OR memberId=?1 ORDER BY purchaseId DESC", {memberId});
}

json AccountService::recharges(const string& memberId) {
    return rows("SELECT rechargeId,created,memberId,m.name AS memberName,amount/100.0 AS amount "
                "FROM recharges JOIN members m USING(memberId) "
                "WHERE ?1='' OR memberId=?1 ORDER BY rechargeId DESC", {memberId});
}

json AccountService::credits(const string& memberId) {
    return rows("SELECT memberId,m.name AS memberName,courseNum,c.name AS courseName,"
                "purchased,attended,remaining,reserved,available "
                "FROM credits JOIN courses c USING(courseNum) JOIN members m USING(memberId) "
                "WHERE ?1='' OR memberId=?1 ORDER BY memberId,courseNum", {memberId});
}
