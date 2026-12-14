#include "ConsoleUI.h"
#include <iostream>
#include <stdexcept>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
using namespace std;
struct Exit {};
struct Cancel {};

string ask(const string& label, bool optional = false) {
    cout << label << " > ";
    string s;
    if (!getline(cin, s)) throw Exit{};
    auto first = s.find_first_not_of(" \t\r");
    if (first == string::npos) {
        if (optional) return "";
        throw runtime_error("输入不能为空");
    }
    s = s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
    if (s == "/") throw Cancel{};
    return s;
}

bool digits(const string& s) {
    return !s.empty() && s.find_first_not_of("0123456789") == string::npos;
}

string number(const string& label, bool optional = false) {
    auto s = ask(label,optional);
    if (s.empty()) return s;
    if (!digits(s) || s.size()>9 || stoi(s)==0) throw runtime_error("请输入正整数");
    return to_string(stoi(s));
}

string money(const string& label, bool allowZero = false, bool optional = false) {
    auto s = ask(label + "（元）",optional);
    if (s.empty()) return s;
    auto dot = s.find('.');
    auto whole = s.substr(0,dot);
    auto fraction = dot == string::npos ? "00" : s.substr(dot+1);
    if (!digits(whole) || whole.size()>10 || !digits(fraction) || fraction.size()>2)
        throw runtime_error("金额最多保留两位小数，整数部分最多十位");
    if (fraction.size()==1) fraction += '0';
    auto cents = stoll(whole + fraction);
    if (!allowZero && cents==0) throw runtime_error("金额必须大于零");
    return to_string(cents);
}

string timestamp(const string& label) {
    auto s = ask(label+"（YYYY-MM-DD HH:MM）");
    tm t{};
    t.tm_isdst = -1;
    istringstream input(s);
    const char* format = "%Y-%m-%d %H:%M";
    input >> get_time(&t,format);
    char buf[32]{};
    if (input.fail() || mktime(&t)==-1 || !strftime(buf,sizeof(buf),format,&t) || s!=buf)
        throw runtime_error("日期或时间无效");
    return s;
}

void display(const string& heading, const GymDatabase::Rows& rows) {
    cout << "\n" << heading << "\n";
    if (rows.empty()) cout << "暂无记录\n";
    for (const auto& row : rows) {
        for (size_t i=0;i<row.size();++i) cout << (i ? " | " : "") << row[i];
        cout << '\n';
    }
}

template<typename Action>
void menu(const string& title, const vector<string>& items, Action action) {
    while (true) {
        cout << "\n==== " << title << " ====\n";
        for (size_t i=0;i<items.size();++i) cout << i+1 << ". " << items[i] << '\n';
        cout << "0. " << (title=="健身房管理系统" ? "退出" : "返回") << "\n";
        try {
            auto s = ask("请选择");
            if (s=="0") return;
            if (!digits(s) || s.size()>2 || stoi(s)<1 || stoi(s)>static_cast<int>(items.size()))
                throw runtime_error("无效选项");
            action(stoi(s));
        } catch (const Cancel&) {
            cout << "已取消\n";
        } catch (const exception& e) {
            cout << "操作失败：" << e.what() << '\n';
        }
    }
}

struct Directory {
    string title, table, key, keyLabel, heading, list, filter;
};
const Directory directories[] = {
    {"会员","members","memberId","卡号","卡号 | 姓名 | 电话 | 类型 | 余额（元）",
     "SELECT memberId,m.name,phone,t.name,printf('%.2f',balance/100.0) FROM members m JOIN member_types t USING(typeId)",
     "memberId,m.name,phone,id"},
    {"课程","courses","courseNum","课程号","课程号 | 名称 | 默认教练工号 | 教练 | 单价（元/课时）",
     "SELECT courseNum,c.name,coachId,h.name,printf('%.2f',price/100.0) FROM courses c JOIN coaches h USING(coachId)",
     "courseNum,c.name,coachId,h.name"},
    {"教练","coaches","coachId","工号","工号 | 姓名 | 电话",
     "SELECT coachId,name,phone FROM coaches","coachId,name,phone,id"},
    {"会员类型","member_types","typeId","类型编号","编号 | 类型 | 实付比例",
     "SELECT typeId,name,percent||'%' FROM member_types","typeId,name"},
    {"场地","venues","venueId","场地号","场地号 | 名称 | 容量",
     "SELECT venueId,name,capacity FROM venues","venueId,name"}
};

void list(GymDatabase& db, int section, const string& keyword = "") {
    const auto& d = directories[section-1];
    string sql = d.list;
    istringstream fields(d.filter);
    string field;
    while (getline(fields,field,',')) {
        sql += (sql==d.list ? " WHERE " : " OR ");
        sql += "instr("+field+",?1)>0";
    }
    display(d.heading,db.query(sql,{keyword}));
}
}

void ConsoleUI::showMainMenu() {
    cout << "操作即时保存。输入 / 可取消当前操作。\n";
    try {
        menu("健身房管理系统",{"会员管理","课程管理","教练管理","会员类型与折扣","场地管理",
            "充值、购课与记录","课程排课","预约与签到"},[&](int n){
            if (n<=5) manage(n);
            if (n==6) accounts();
            if (n==7) schedule();
            if (n==8) bookings();
        });
    } catch (const Exit&) {}
}

void ConsoleUI::manage(int section) {
    const auto& d = directories[section-1];
    menu(d.title+"管理",{"新增","全部记录","关键词搜索","修改资料","删除"},[&](int action){
        if (action==2) return list(db,section);
        if (action==3) return list(db,section,ask("搜索关键词"));
        bool add = action==1;
        string key;
        if (!add || section!=1)
            key = section==4 ? number("类型编号（1–9999）") : ask(d.keyLabel);
        if (!add) {
            if (db.query("SELECT 1 FROM "+d.table+" WHERE "+d.key+"=?",{key}).empty())
                throw runtime_error("编号不存在");
            if (action==5) {
                if (ask("确认删除 "+key+"？输入 y 确认")!="y") throw Cancel{};
                db.change("DELETE FROM "+d.table+" WHERE "+d.key+"=?",{key});
                cout << "删除成功\n";
                return;
            }
        }
        if (!add) cout << "修改时按回车保留原值。\n";
        auto field = [add](const string& label){ return ask(label,!add); };
        switch(section) {
            case 1: {
                list(db,4);
                GymDatabase::Row data{number("类型编号",!add),field("身份证号"),field("姓名"),field("电话")};
                if (add) {
                    auto card = db.registerMember(data,money("初始充值，可填 0",true));
                    cout << "注册成功，卡号 " << card << '\n';
                    return;
                }
                data.push_back(key);
                db.change("UPDATE members SET "
                              "typeId=coalesce(nullif(?,''),typeId),id=coalesce(nullif(?,''),id),name=coalesce(nullif(?,''),name),phone=coalesce(nullif(?,''),phone)"
                              " WHERE memberId=?",data);
                break;
            }
            case 2:
                list(db,3);
                db.change(add ? "INSERT INTO courses(name,coachId,price,courseNum) VALUES(?,?,?,?)"
                              : "UPDATE courses SET "
                              "name=coalesce(nullif(?,''),name),coachId=coalesce(nullif(?,''),coachId),price=coalesce(nullif(?,''),price)"
                              " WHERE courseNum=?",
                          {field("课程名称"),field("默认教练工号"),money("每课时单价",false,!add),key});
                break;
            case 3:
                db.change(add ? "INSERT INTO coaches(id,name,phone,coachId) VALUES(?,?,?,?)"
                              : "UPDATE coaches SET "
                              "id=coalesce(nullif(?,''),id),name=coalesce(nullif(?,''),name),phone=coalesce(nullif(?,''),phone)"
                              " WHERE coachId=?",
                          {field("身份证号"),field("姓名"),field("电话"),key});
                break;
            case 4:
                db.change(add ? "INSERT INTO member_types(name,percent,typeId) VALUES(?,?,?)"
                              : "UPDATE member_types SET "
                              "name=coalesce(nullif(?,''),name),percent=coalesce(nullif(?,''),percent)"
                              " WHERE typeId=?",
                          {field("类型名称"),number("实付百分比（九折填 90，原价填 100）",!add),key});
                break;
            case 5:
                db.change(add ? "INSERT INTO venues(name,capacity,venueId) VALUES(?,?,?)"
                              : "UPDATE venues SET "
                              "name=coalesce(nullif(?,''),name),capacity=coalesce(nullif(?,''),capacity)"
                              " WHERE venueId=?",
                          {field("场地名称"),number("容量",!add),key});
                break;
        }
        cout << "保存成功\n";
    });
}

void ConsoleUI::listCredits(const string& card) {
    display("卡号 | 课程号 | 课程 | 已购 | 已核销 | 剩余 | 待签到 | 可预约",
        db.query("SELECT memberId,courseNum,name,purchased,attended,remaining,reserved,available "
                 "FROM credits JOIN courses USING(courseNum) WHERE ?1='' OR memberId=?1",{card}));
}

void ConsoleUI::accounts() {
    menu("会员账户",{"充值","购买课时","充值记录","消费记录","剩余课时"},[&](int n){
        auto card = ask(n<=2 ? "会员卡号" : "会员卡号（回车查看全部）",n>2);
        if (n<=2) {
            auto account = db.query("SELECT m.name,t.name,percent||'%',printf('%.2f',balance/100.0) "
                                    "FROM members m JOIN member_types t USING(typeId) WHERE memberId=?",{card});
            if (account.empty()) throw runtime_error("卡号不存在");
            display("会员 | 类型 | 实付比例 | 当前余额（元）",account);
            if (n==1) {
                db.change("INSERT INTO recharges(memberId,amount) VALUES(?,?)",{card,money("充值金额")});
                cout << "充值成功";
            } else {
                list(db,2);
                auto course = ask("课程号");
                auto units = number("购买课时数（1–10000）");
                auto paid = db.query(R"SQL(
                    INSERT INTO purchases(memberId,courseNum,units,price,percent)
                    SELECT memberId,courseNum,?3,price,percent
                    FROM members JOIN member_types USING(typeId) CROSS JOIN courses
                    WHERE memberId=?1 AND courseNum=?2 RETURNING printf('%.2f',total/100.0)
                )SQL",{card,course,units});
                if (paid.empty()) throw runtime_error("会员或课程不存在");
                cout << "购买成功，实付 " << paid[0][0] << " 元";
            }
            cout << "，余额 " << db.query("SELECT printf('%.2f',balance/100.0) FROM members WHERE memberId=?",{card})[0][0] << " 元\n";
        } else if (n==3) {
            display("时间 | 卡号 | 充值金额（元）",
                db.query("SELECT created,memberId,printf('%.2f',amount/100.0) FROM recharges "
                         "WHERE ?1='' OR memberId=?1 ORDER BY rechargeId DESC",{card}));
        } else if (n==4) {
            display("时间 | 卡号 | 课程号 | 课程 | 课时 | 原单价 | 实付比例 | 实付（元）",
                db.query("SELECT created,memberId,courseNum,name,units,printf('%.2f',p.price/100.0),"
                         "percent||'%',printf('%.2f',total/100.0) FROM purchases p JOIN courses USING(courseNum) "
                         "WHERE ?1='' OR memberId=?1 ORDER BY purchaseId DESC",{card}));
        } else listCredits(card);
    });
}

void ConsoleUI::listSessions() {
    display("排课号 | 课程号 | 名称 | 工号 | 教练 | 场地 | 开始 | 结束 | 已约/上限",
        db.query(R"SQL(
            SELECT s.sessionId,s.courseNum,c.name,s.coachId,h.name,v.name,starts,ends,
                   count(b.bookingId)||'/'||seats
            FROM schedules s JOIN courses c ON c.courseNum=s.courseNum
            JOIN coaches h ON h.coachId=s.coachId JOIN venues v USING(venueId)
            LEFT JOIN bookings b USING(sessionId) GROUP BY s.sessionId ORDER BY starts
        )SQL"));
}

void ConsoleUI::schedule() {
    menu("课程排课",{"新增排课","查看课表","删除无预约排课"},[&](int n){
        if (n==2) return listSessions();
        if (n==3) {
            db.change("DELETE FROM schedules WHERE sessionId=?",{number("排课号")});
            cout << "排课已删除\n";
            return;
        }
        list(db,2);
        auto course = ask("课程号");
        list(db,3);
        auto coach = ask("教练工号（回车使用默认教练）",true);
        list(db,5);
        auto venue = ask("场地号");
        auto start = timestamp("开始时间");
        auto end = timestamp("结束时间");
        auto seats = number("预约人数上限");
        auto rows = db.query(R"SQL(
            INSERT INTO schedules(courseNum,coachId,venueId,starts,ends,seats)
            SELECT courseNum,coalesce(nullif(?2,''),coachId),?3,?4,?5,?6 FROM courses
            WHERE courseNum=?1 RETURNING sessionId
        )SQL",{course,coach,venue,start,end,seats});
        if (rows.empty()) throw runtime_error("课程不存在");
        cout << "排课成功，排课号 " << rows[0][0] << '\n';
    });
}

void ConsoleUI::listBookings(const string& card) {
    display("预约号 | 卡号 | 会员 | 排课号 | 课程 | 开始 | 状态或签到时间",
        db.query(R"SQL(
            SELECT bookingId,memberId,m.name,sessionId,c.name,starts,
                   ifnull(checked,CASE WHEN ends<=strftime('%Y-%m-%d %H:%M','now','localtime')
                                      THEN '未到课' ELSE '待签到' END)
            FROM bookings JOIN members m USING(memberId) JOIN schedules USING(sessionId)
            JOIN courses c USING(courseNum) LEFT JOIN attendance USING(bookingId)
            WHERE ?1='' OR memberId=?1 ORDER BY starts DESC
        )SQL",{card}));
}

void ConsoleUI::bookings() {
    menu("预约与签到",{"预约课程","查询预约和签到","取消预约","签到核销"},[&](int n){
        if (n==2) return listBookings(ask("会员卡号（回车查看全部）",true));
        auto card = ask("会员卡号");
        if (n==1) {
            listCredits(card);
            listSessions();
            db.change("INSERT INTO bookings(memberId,sessionId) VALUES(?,?)",{card,number("排课号")});
            cout << "预约成功\n";
        } else {
            listBookings(card);
            auto session = number("排课号");
            if (n==3) {
                db.change("DELETE FROM bookings WHERE memberId=? AND sessionId=? "
                          "AND bookingId NOT IN (SELECT bookingId FROM attendance) "
                          "AND sessionId IN (SELECT sessionId FROM schedules WHERE ends>strftime('%Y-%m-%d %H:%M','now','localtime'))",
                          {card,session},"无可取消的预约");
                cout << "已取消预约\n";
            } else {
                db.change("INSERT INTO attendance(bookingId) SELECT bookingId FROM bookings WHERE memberId=? AND sessionId=?",
                          {card,session},"未找到预约");
                cout << "签到成功，已核销 1 课时\n";
            }
        }
        listCredits(card);
    });
}
