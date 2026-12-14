#include "MemberService.h"

using namespace std;
using json = nlohmann::json;

const Service::Directory MemberService::members{
    "members", "memberId",
    "SELECT memberId,m.id AS idCard,m.name,phone,typeId,t.name AS typeName,t.percent,"
    "balance/100.0 AS balance FROM members m JOIN member_types t USING(typeId)",
    "memberId,m.name,phone,m.id", "memberId"
};

json MemberService::listMembers(const string& keyword) {
    return search(members, keyword);
}

json MemberService::removeMember(const string& key) {
    return remove(members, key);
}

const Service::Directory MemberService::types{
    "member_types", "typeId",
    "SELECT typeId,name,percent,"
    "(SELECT count(*) FROM members m WHERE m.typeId=t.typeId) AS memberCount FROM member_types t",
    "typeId,name", "typeId"
};

json MemberService::listTypes(const string& keyword) {
    return search(types, keyword);
}

json MemberService::removeType(const string& key) {
    return remove(types, key);
}

json MemberService::registerMember(const json& body) {
    Row data{number(body, "typeId", "会员类型"), text(body, "idCard", "身份证号"),
             text(body, "name", "姓名"), text(body, "phone", "电话")};
    auto initial = money(body, "initial", "初始充值", true, true);
    string card;
    db.transaction([&] {
        card = db.query(R"SQL(
            INSERT INTO members(memberId,typeId,id,name,phone)
            VALUES(?1 || printf('%07d',abs(random()%10000000)),?1,?2,?3,?4)
            RETURNING memberId
        )SQL", data)[0][0];
        if (!initial.empty() && initial != "0")
            db.change("INSERT INTO recharges(memberId,amount) VALUES(?,?)", {card, initial});
    });
    return json{{"memberId", card}};
}

json MemberService::updateMember(const string& key, const json& body) {
    require(members, key);
    db.change("UPDATE members SET typeId=coalesce(nullif(?,''),typeId),id=coalesce(nullif(?,''),id),"
              "name=coalesce(nullif(?,''),name),phone=coalesce(nullif(?,''),phone) WHERE memberId=?",
              {number(body, "typeId", "会员类型", true), text(body, "idCard", "", true),
               text(body, "name", "", true), text(body, "phone", "", true), key});
    return json{{"ok", true}};
}

json MemberService::createType(const json& body) {
    db.change("INSERT INTO member_types(name,percent,typeId) VALUES(?,?,?)",
              {text(body, "name", "类型名称"), number(body, "percent", "实付百分比"),
               number(body, "typeId", "类型编号")});
    return json{{"ok", true}};
}

json MemberService::updateType(const string& key, const json& body) {
    require(types, key);
    db.change("UPDATE member_types SET name=coalesce(nullif(?,''),name),"
              "percent=coalesce(nullif(?,''),percent) WHERE typeId=?",
              {text(body, "name", "", true), number(body, "percent", "实付百分比", true), key});
    return json{{"ok", true}};
}
