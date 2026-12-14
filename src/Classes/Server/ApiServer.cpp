#include "ApiServer.h"
#include "httplib.h"
#include "json.hpp"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
using namespace std;
using json = nlohmann::json;
using Row = GymDatabase::Row;

const string NOW = "strftime('%Y-%m-%d %H:%M','now','localtime')";

// 业务错误：返回给前端显示
struct NotFound : runtime_error { using runtime_error::runtime_error; };

// ---------- 参数校验（规则与原控制台保持一致） ----------
string trim(const string& s) {
    auto first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

string text(const json& body, const char* key, const string& label, bool optional = false) {
    string s;
    if (body.contains(key) && !body[key].is_null())
        s = trim(body[key].is_string() ? body[key].get<string>() : body[key].dump());
    if (s.empty() && !optional) throw runtime_error(label + "不能为空");
    return s;
}

bool digits(const string& s) {
    return !s.empty() && s.find_first_not_of("0123456789") == string::npos;
}

string number(const json& body, const char* key, const string& label, bool optional = false) {
    auto s = text(body, key, label, optional);
    if (s.empty()) return s;
    if (!digits(s) || s.size() > 9 || stoi(s) == 0) throw runtime_error(label + "必须为正整数");
    return to_string(stoi(s));
}

// 元 → 分（字符串），最多两位小数
string money(const json& body, const char* key, const string& label,
             bool allowZero = false, bool optional = false) {
    auto s = text(body, key, label, optional);
    if (s.empty()) return s;
    auto dot = s.find('.');
    auto whole = s.substr(0, dot);
    string fraction = dot == string::npos ? "00" : s.substr(dot + 1);
    if (!digits(whole) || whole.size() > 10 || !digits(fraction) || fraction.size() > 2)
        throw runtime_error(label + "最多保留两位小数，整数部分最多十位");
    if (fraction.size() == 1) fraction += '0';
    auto cents = stoll(whole + fraction);
    if (!allowZero && cents == 0) throw runtime_error(label + "必须大于零");
    return to_string(cents);
}

string timestamp(const json& body, const char* key, const string& label) {
    auto s = text(body, key, label);
    tm t{};
    t.tm_isdst = -1;
    istringstream input(s);
    const char* format = "%Y-%m-%d %H:%M";
    input >> get_time(&t, format);
    char buf[32]{};
    if (input.fail() || mktime(&t) == -1 || !strftime(buf, sizeof(buf), format, &t) || s != buf)
        throw runtime_error(label + "无效，格式应为 YYYY-MM-DD HH:MM");
    return s;
}

string param(const httplib::Request& req, const char* key) {
    return req.has_param(key) ? trim(req.get_param_value(key)) : "";
}

// ---------- 实体目录 ----------
struct Directory {
    string path, table, key, list, filter, order;
};
const Directory directories[] = {
    {"members", "members", "memberId",
     "SELECT memberId,m.id AS idCard,m.name,phone,typeId,t.name AS typeName,t.percent,"
     "balance/100.0 AS balance FROM members m JOIN member_types t USING(typeId)",
     "memberId,m.name,phone,m.id", "memberId"},
    {"courses", "courses", "courseNum",
     "SELECT courseNum,c.name,coachId,h.name AS coachName,price/100.0 AS price "
     "FROM courses c JOIN coaches h USING(coachId)",
     "courseNum,c.name,coachId,h.name", "courseNum"},
    {"coaches", "coaches", "coachId",
     "SELECT coachId,id AS idCard,name,phone,"
     "(SELECT count(*) FROM courses c WHERE c.coachId=coaches.coachId) AS courseCount FROM coaches",
     "coachId,name,phone,id", "coachId"},
    {"member-types", "member_types", "typeId",
     "SELECT typeId,name,percent,"
     "(SELECT count(*) FROM members m WHERE m.typeId=t.typeId) AS memberCount FROM member_types t",
     "typeId,name", "typeId"},
    {"venues", "venues", "venueId",
     "SELECT venueId,name,capacity FROM venues", "venueId,name", "venueId"},
};
}

void ApiServer::routes(httplib::Server& server) {
    // SQLite 结果 → JSON（保留整数/浮点/NULL 类型）
    auto rows = [this](const string& sql, const Row& params = {}) {
        json out = json::array();
        db.each(sql, params, [&out](sqlite3_stmt* s) {
            json row = json::object();
            for (int col = 0; col < sqlite3_column_count(s); ++col) {
                string name = sqlite3_column_name(s, col);
                switch (sqlite3_column_type(s, col)) {
                    case SQLITE_INTEGER: row[name] = sqlite3_column_int64(s, col); break;
                    case SQLITE_FLOAT:   row[name] = sqlite3_column_double(s, col); break;
                    case SQLITE_NULL:    row[name] = nullptr; break;
                    default: row[name] = reinterpret_cast<const char*>(sqlite3_column_text(s, col));
                }
            }
            out.push_back(std::move(row));
        });
        return out;
    };
    auto one = [rows](const string& sql, const Row& params = {}) {
        auto r = rows(sql, params);
        return r.empty() ? json(nullptr) : r[0];
    };
    auto balance = [this](const string& card) {
        return stod(db.query("SELECT balance/100.0 FROM members WHERE memberId=?", {card})[0][0]);
    };

    using Handler = function<json(const httplib::Request&, const json&)>;
    auto handle = [this](Handler h) {
        return [this, h](const httplib::Request& req, httplib::Response& res) {
            json reply;
            try {
                json body = req.body.empty() ? json::object() : json::parse(req.body);
                if (!body.is_object()) throw runtime_error("请求体必须为 JSON 对象");
                lock_guard<mutex> guard(lock);
                reply = h(req, body);
            } catch (const json::exception&) {
                res.status = 400;
                reply = {{"error", "请求格式错误"}};
            } catch (const NotFound& e) {
                res.status = 404;
                reply = {{"error", e.what()}};
            } catch (const exception& e) {
                res.status = 400;
                reply = {{"error", e.what()}};
            }
            res.set_content(reply.dump(-1, ' ', false, json::error_handler_t::replace),
                            "application/json; charset=utf-8");
        };
    };
    auto require = [this](const Directory& d, const string& key) {
        if (db.query("SELECT 1 FROM " + d.table + " WHERE " + d.key + "=?", {key}).empty())
            throw NotFound("编号不存在");
    };

    // ---------- 概览 ----------
    server.Get("/api/stats", handle([=](auto&, auto&) {
        json stats = one(
            "SELECT (SELECT count(*) FROM members) AS members,"
            "(SELECT count(*) FROM coaches) AS coaches,"
            "(SELECT count(*) FROM courses) AS courses,"
            "(SELECT count(*) FROM venues) AS venues,"
            "(SELECT ifnull(sum(balance),0)/100.0 FROM members) AS balance,"
            "(SELECT ifnull(sum(amount),0)/100.0 FROM recharges) AS recharged,"
            "(SELECT ifnull(sum(total),0)/100.0 FROM purchases) AS revenue,"
            "(SELECT count(*) FROM schedules WHERE date(starts)=date('now','localtime')) AS todaySessions,"
            "(SELECT count(*) FROM bookings JOIN schedules USING(sessionId) WHERE ends>" + NOW +
            " AND bookingId NOT IN (SELECT bookingId FROM attendance)) AS pendingBookings");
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
    }));

    // ---------- 通用目录：列表 / 搜索 / 删除 ----------
    for (const auto& d : directories) {
        server.Get("/api/" + d.path, handle([=](auto& req, auto&) {
            string sql = d.list;
            istringstream fields(d.filter);
            string field;
            bool first = true;
            while (getline(fields, field, ',')) {
                sql += first ? " WHERE " : " OR ";
                sql += "instr(" + field + ",?1)>0";
                first = false;
            }
            return rows(sql + " ORDER BY " + d.order, {param(req, "q")});
        }));
        server.Delete("/api/" + d.path + "/:key", handle([=](auto& req, auto&) {
            auto key = req.path_params.at("key");
            require(d, key);
            db.change("DELETE FROM " + d.table + " WHERE " + d.key + "=?", {key});
            return json{{"ok", true}};
        }));
    }
    const auto& members = directories[0];
    const auto& courses = directories[1];
    const auto& coaches = directories[2];
    const auto& types = directories[3];
    const auto& venues = directories[4];

    // ---------- 会员 ----------
    server.Post("/api/members", handle([=](auto&, auto& b) {
        Row data{number(b, "typeId", "会员类型"), text(b, "idCard", "身份证号"),
                 text(b, "name", "姓名"), text(b, "phone", "电话")};
        auto initial = money(b, "initial", "初始充值", true, true);
        auto card = db.registerMember(data, initial.empty() ? "0" : initial);
        return json{{"memberId", card}};
    }));
    server.Put("/api/members/:key", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(members, key);
        db.change("UPDATE members SET typeId=coalesce(nullif(?,''),typeId),id=coalesce(nullif(?,''),id),"
                  "name=coalesce(nullif(?,''),name),phone=coalesce(nullif(?,''),phone) WHERE memberId=?",
                  {number(b, "typeId", "会员类型", true), text(b, "idCard", "", true),
                   text(b, "name", "", true), text(b, "phone", "", true), key});
        return json{{"ok", true}};
    }));
    server.Post("/api/members/:key/recharge", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(members, key);
        db.change("INSERT INTO recharges(memberId,amount) VALUES(?,?)", {key, money(b, "amount", "充值金额")});
        return json{{"balance", balance(key)}};
    }));

    // ---------- 课程 ----------
    server.Post("/api/courses", handle([=](auto&, auto& b) {
        db.change("INSERT INTO courses(name,coachId,price,courseNum) VALUES(?,?,?,?)",
                  {text(b, "name", "课程名称"), text(b, "coachId", "默认教练"),
                   money(b, "price", "每课时单价"), text(b, "courseNum", "课程号")});
        return json{{"ok", true}};
    }));
    server.Put("/api/courses/:key", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(courses, key);
        db.change("UPDATE courses SET name=coalesce(nullif(?,''),name),coachId=coalesce(nullif(?,''),coachId),"
                  "price=coalesce(nullif(?,''),price) WHERE courseNum=?",
                  {text(b, "name", "", true), text(b, "coachId", "", true),
                   money(b, "price", "每课时单价", false, true), key});
        return json{{"ok", true}};
    }));

    // ---------- 教练 ----------
    server.Post("/api/coaches", handle([=](auto&, auto& b) {
        db.change("INSERT INTO coaches(id,name,phone,coachId) VALUES(?,?,?,?)",
                  {text(b, "idCard", "身份证号"), text(b, "name", "姓名"),
                   text(b, "phone", "电话"), text(b, "coachId", "工号")});
        return json{{"ok", true}};
    }));
    server.Put("/api/coaches/:key", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(coaches, key);
        db.change("UPDATE coaches SET id=coalesce(nullif(?,''),id),name=coalesce(nullif(?,''),name),"
                  "phone=coalesce(nullif(?,''),phone) WHERE coachId=?",
                  {text(b, "idCard", "", true), text(b, "name", "", true), text(b, "phone", "", true), key});
        return json{{"ok", true}};
    }));

    // ---------- 会员类型 ----------
    server.Post("/api/member-types", handle([=](auto&, auto& b) {
        db.change("INSERT INTO member_types(name,percent,typeId) VALUES(?,?,?)",
                  {text(b, "name", "类型名称"), number(b, "percent", "实付百分比"),
                   number(b, "typeId", "类型编号")});
        return json{{"ok", true}};
    }));
    server.Put("/api/member-types/:key", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(types, key);
        db.change("UPDATE member_types SET name=coalesce(nullif(?,''),name),"
                  "percent=coalesce(nullif(?,''),percent) WHERE typeId=?",
                  {text(b, "name", "", true), number(b, "percent", "实付百分比", true), key});
        return json{{"ok", true}};
    }));

    // ---------- 场地 ----------
    server.Post("/api/venues", handle([=](auto&, auto& b) {
        db.change("INSERT INTO venues(name,capacity,venueId) VALUES(?,?,?)",
                  {text(b, "name", "场地名称"), number(b, "capacity", "容量"), text(b, "venueId", "场地号")});
        return json{{"ok", true}};
    }));
    server.Put("/api/venues/:key", handle([=](auto& req, auto& b) {
        auto key = req.path_params.at("key");
        require(venues, key);
        db.change("UPDATE venues SET name=coalesce(nullif(?,''),name),"
                  "capacity=coalesce(nullif(?,''),capacity) WHERE venueId=?",
                  {text(b, "name", "", true), number(b, "capacity", "容量", true), key});
        return json{{"ok", true}};
    }));

    // ---------- 购课与流水 ----------
    server.Post("/api/purchases", handle([=](auto&, auto& b) {
        auto card = text(b, "memberId", "会员卡号");
        auto paid = db.query(
            "INSERT INTO purchases(memberId,courseNum,units,price,percent) "
            "SELECT memberId,courseNum,?3,price,percent FROM members JOIN member_types USING(typeId) "
            "CROSS JOIN courses WHERE memberId=?1 AND courseNum=?2 RETURNING total",
            {card, text(b, "courseNum", "课程号"), number(b, "units", "购买课时数")});
        if (paid.empty()) throw NotFound("会员或课程不存在");
        return json{{"paid", stoll(paid[0][0]) / 100.0}, {"balance", balance(card)}};
    }));
    server.Get("/api/purchases", handle([=](auto& req, auto&) {
        return rows("SELECT purchaseId,created,memberId,m.name AS memberName,courseNum,c.name AS courseName,"
                    "units,p.price/100.0 AS price,p.percent,total/100.0 AS total "
                    "FROM purchases p JOIN members m USING(memberId) JOIN courses c USING(courseNum) "
                    "WHERE ?1='' OR memberId=?1 ORDER BY purchaseId DESC", {param(req, "memberId")});
    }));
    server.Get("/api/recharges", handle([=](auto& req, auto&) {
        return rows("SELECT rechargeId,created,memberId,m.name AS memberName,amount/100.0 AS amount "
                    "FROM recharges JOIN members m USING(memberId) "
                    "WHERE ?1='' OR memberId=?1 ORDER BY rechargeId DESC", {param(req, "memberId")});
    }));
    server.Get("/api/credits", handle([=](auto& req, auto&) {
        return rows("SELECT memberId,m.name AS memberName,courseNum,c.name AS courseName,"
                    "purchased,attended,remaining,reserved,available "
                    "FROM credits JOIN courses c USING(courseNum) JOIN members m USING(memberId) "
                    "WHERE ?1='' OR memberId=?1 ORDER BY memberId,courseNum", {param(req, "memberId")});
    }));

    // ---------- 排课 ----------
    server.Get("/api/schedules", handle([=](auto&, auto&) {
        return rows("SELECT s.sessionId,s.courseNum,c.name AS courseName,s.coachId,h.name AS coachName,"
                    "venueId,v.name AS venueName,starts,ends,seats,count(b.bookingId) AS booked,"
                    "ends<=" + NOW + " AS ended "
                    "FROM schedules s JOIN courses c ON c.courseNum=s.courseNum "
                    "JOIN coaches h ON h.coachId=s.coachId JOIN venues v USING(venueId) "
                    "LEFT JOIN bookings b USING(sessionId) GROUP BY s.sessionId ORDER BY starts DESC");
    }));
    server.Post("/api/schedules", handle([=](auto&, auto& b) {
        auto created = db.query(
            "INSERT INTO schedules(courseNum,coachId,venueId,starts,ends,seats) "
            "SELECT courseNum,coalesce(nullif(?2,''),coachId),?3,?4,?5,?6 FROM courses "
            "WHERE courseNum=?1 RETURNING sessionId",
            {text(b, "courseNum", "课程"), text(b, "coachId", "", true), text(b, "venueId", "场地"),
             timestamp(b, "starts", "开始时间"), timestamp(b, "ends", "结束时间"),
             number(b, "seats", "预约人数上限")});
        if (created.empty()) throw NotFound("课程不存在");
        return json{{"sessionId", stoll(created[0][0])}};
    }));
    server.Delete("/api/schedules/:key", handle([=](auto& req, auto&) {
        db.change("DELETE FROM schedules WHERE sessionId=?",
                  {number(json{{"id", req.path_params.at("key")}}, "id", "排课号")}, "排课不存在");
        return json{{"ok", true}};
    }));

    // ---------- 预约与签到 ----------
    server.Get("/api/bookings", handle([=](auto& req, auto&) {
        return rows("SELECT bookingId,memberId,m.name AS memberName,sessionId,c.name AS courseName,starts,ends,"
                    "checked,CASE WHEN checked IS NOT NULL THEN '已签到' WHEN ends<=" + NOW +
                    " THEN '未到课' ELSE '待签到' END AS status "
                    "FROM bookings JOIN members m USING(memberId) JOIN schedules USING(sessionId) "
                    "JOIN courses c USING(courseNum) LEFT JOIN attendance USING(bookingId) "
                    "WHERE ?1='' OR memberId=?1 ORDER BY starts DESC", {param(req, "memberId")});
    }));
    server.Post("/api/bookings", handle([=](auto&, auto& b) {
        db.change("INSERT INTO bookings(memberId,sessionId) VALUES(?,?)",
                  {text(b, "memberId", "会员卡号"), number(b, "sessionId", "排课号")});
        return json{{"ok", true}};
    }));
    server.Delete("/api/bookings/:key", handle([=](auto& req, auto&) {
        db.change("DELETE FROM bookings WHERE bookingId=? "
                  "AND bookingId NOT IN (SELECT bookingId FROM attendance) "
                  "AND sessionId IN (SELECT sessionId FROM schedules WHERE ends>" + NOW + ")",
                  {req.path_params.at("key")}, "无可取消的预约");
        return json{{"ok", true}};
    }));
    server.Post("/api/bookings/:key/checkin", handle([=](auto& req, auto&) {
        db.change("INSERT INTO attendance(bookingId) SELECT bookingId FROM bookings WHERE bookingId=?",
                  {req.path_params.at("key")}, "未找到预约");
        return json{{"ok", true}};
    }));
}

bool ApiServer::run(const std::string& host, int port, const std::string& staticDir) {
    httplib::Server server;
    routes(server);

    bool hosting = !staticDir.empty() && std::filesystem::is_directory(staticDir);
    if (hosting) {
        server.set_mount_point("/", staticDir);
        // 前端为单页应用：未知的非 API 路径回退到 index.html
        auto index = std::filesystem::path(staticDir) / "index.html";
        server.set_error_handler([index](const httplib::Request& req, httplib::Response& res) {
            if (res.status == 404 && req.method == "GET" && req.path.rfind("/api/", 0) != 0) {
                std::ifstream file(index, std::ios::binary);
                if (file) {
                    std::stringstream content;
                    content << file.rdbuf();
                    res.status = 200;
                    res.set_content(content.str(), "text/html; charset=utf-8");
                }
            }
        });
    }

    std::cout << "健身房管理系统 API 已启动: http://" << host << ':' << port << "/api\n";
    if (hosting) std::cout << "前端页面: http://" << host << ':' << port << "/\n";
    std::cout << "按 Ctrl+C 停止服务" << std::endl;
    return server.listen(host, port);
}
