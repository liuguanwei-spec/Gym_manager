#include "ApiServer.h"
#include "AuthApi.h"
#include "Reports.h"
#include "services/MemberService.h"
#include "services/AccountService.h"
#include "services/CourseService.h"
#include "services/PurchaseService.h"
#include "services/ScheduleService.h"
#include "services/BookingService.h"
#include "httplib.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <filesystem>
#include <limits>
#include <mutex>

namespace {
using namespace api;
using namespace std;
using Request = httplib::Request;
using Action = function<Json(const Request&, const Json&)>;

string now() {
    time_t t = time(nullptr);
    tm local{};
    localtime_r(&t, &local);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
    return buf;
}

// 调用方持有请求锁. 微秒时间戳在同一进程内单调递增.
int64_t nextId() {
    using namespace chrono;
    static int64_t last = 0;
    int64_t stamp = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    last = max(last + 1, stamp);
    return last;
}

string key(const Request& req) { return req.path_params.at("key"); }

int small(int64_t value) {
    if (value > numeric_limits<int>::max()) throw invalid_argument("数值超出范围");
    return static_cast<int>(value);
}

int countField(const Json& body, const char* field) {
    return small(number(body, field, field));
}

string timestamp(string value) {
    if (value.size() == 16) value += ":00";
    if (value.size() == 19 && value[10] == 'T') value[10] = ' ';
    return value;
}

void respond(httplib::Response& res, int status, const Json& body) {
    res.status = status;
    res.set_header("Cache-Control", "no-store");
    res.set_content(body.dump(-1, ' ', false, Json::error_handler_t::replace),
                    "application/json; charset=utf-8");
}
} // namespace

void ApiServer::run(int port) {
    MemberService members(db_);
    CourseService catalog(db_);
    AccountService accounts(db_);
    PurchaseService purchases(db_);
    ScheduleService schedules(db_);
    BookingService bookings(db_);
    Reports reports(db_);
    AuthApi auth(db_);
    mutex lock;
    httplib::Server server;
    server.set_payload_max_length(1024 * 1024);

    // 所有服务共用一个数据库连接, 单次请求的事务不可与其他请求交叉执行.
    auto handle = [&](Action action = {}) {
        return [&, action = std::move(action)](const Request& req, httplib::Response& res) {
            try {
                auto contentType = req.get_header_value("Content-Type");
                if ((req.method == "POST" || req.method == "PUT") &&
                    trim(contentType.substr(0, contentType.find(';'))) != "application/json") {
                    respond(res, 415, {{"error", "请使用 application/json"}});
                    return;
                }
                Json body = req.body.empty() ? Json::object() : Json::parse(req.body);
                if (!body.is_object()) throw invalid_argument("请求体必须为 JSON 对象");
                lock_guard<mutex> guard(lock);
                if (!auth.allowed(req)) {
                    respond(res, 401, {{"error", "请先登录管理员账号"}});
                    return;
                }
                if (!action) {
                    auto reply = auth.process(req, res, body);
                    respond(res, res.status == 401 ? 401 : 200, reply);
                    return;
                }
                respond(res, 200, action(req, body));
            } catch (const Json::exception&) {
                respond(res, 400, {{"error", "JSON 格式或字段类型错误"}});
            } catch (const invalid_argument& e) {
                respond(res, 400, {{"error", e.what()}});
            } catch (const runtime_error& e) {
                string message = e.what();
                int status = 400;
                if (message.find("UNIQUE constraint") != string::npos) {
                    status = 409;
                    message = "编号, 名称或其他唯一字段重复";
                } else if (message.find("FOREIGN KEY constraint") != string::npos) {
                    status = 409;
                    message = "关联记录不存在或已被引用";
                } else if (message.starts_with("SQL")) {
                    status = 500;
                    cerr << message << '\n';
                    message = "数据库操作失败";
                } else if (message.ends_with("不存在")) {
                    status = 404;
                }
                respond(res, status, {{"error", message}});
            } catch (const exception& e) {
                cerr << e.what() << '\n';
                respond(res, 500, {{"error", "服务器内部错误"}});
            }
        };
    };

    server.Get("/api/auth/me", handle());
    server.Post("/api/auth/login", handle());
    server.Post("/api/auth/logout", handle());
    server.Get("/api/health", handle([](auto&, auto&) { return ok(); }));
    server.Get("/api/members", handle([&](const Request& req, const Json&) {
        return reports.members(trim(req.get_param_value("q")));
    }));
    server.Get("/api/member-types", handle([&](const Request& req, const Json&) {
        return reports.memberTypes(trim(req.get_param_value("q")), auth.isAdmin(req));
    }));
    server.Get("/api/coaches", handle([&](const Request& req, const Json&) {
        return reports.coaches(trim(req.get_param_value("q")), auth.isAdmin(req));
    }));
    server.Get("/api/venues", handle([&](const Request& req, const Json&) {
        return reports.venues(trim(req.get_param_value("q")));
    }));
    server.Get("/api/courses", handle([&](const Request& req, const Json&) {
        return reports.courses(trim(req.get_param_value("q")));
    }));
    server.Get("/api/recharges", handle([&](const Request& req, const Json&) {
        return reports.recharges(trim(req.get_param_value("memberId")));
    }));
    server.Get("/api/purchases", handle([&](const Request& req, const Json&) {
        return reports.purchases(trim(req.get_param_value("memberId")));
    }));
    server.Get("/api/credits", handle([&](const Request& req, const Json&) {
        return reports.credits(trim(req.get_param_value("memberId")));
    }));
    server.Get("/api/schedules", handle([&](const Request&, const Json&) {
        return reports.schedules();
    }));
    server.Get("/api/bookings", handle([&](const Request& req, const Json&) {
        return reports.bookings(trim(req.get_param_value("memberId")));
    }));
    server.Get("/api/stats", handle([&](const Request&, const Json&) {
        return reports.stats();
    }));

    // 会员和会员类型. PUT 只修改传入字段, 账户余额必须通过业务流水变更.
    server.Post("/api/members", handle([&](const Request&, const Json& b) {
        auto id = text(b, "memberId");
        if (id.empty()) id = "M" + to_string(nextId());
        auto amount = optionalMoney(b, "initial", "初始充值").value_or(0);
        optional<Recharge> initial;
        if (amount) initial.emplace(nextId(), id, amount, now());
        members.registerMember({text(b, "idCard"), text(b, "name"), text(b, "phone"),
                                id, countField(b, "typeId")}, initial);
        return Json{{"memberId", id}};
    }));
    server.Put("/api/members/:key", handle([&](const Request& req, const Json& b) {
        auto m = members.getMember(key(req));
        if (b.contains("name")) m.setName(text(b, "name"));
        if (b.contains("idCard")) m.setId(text(b, "idCard"));
        if (b.contains("phone")) m.setPhoneNumber(text(b, "phone"));
        if (b.contains("typeId")) m.setTypeId(countField(b, "typeId"));
        members.updateMember(m);
        return ok();
    }));
    server.Post("/api/member-types", handle([&](const Request&, const Json& b) {
        members.addMemberType({countField(b, "typeId"), text(b, "name"), countField(b, "percent")});
        return ok();
    }));
    server.Put("/api/member-types/:key", handle([&](const Request& req, const Json& b) {
        auto type = members.getMemberType(small(integer(key(req), "类型编号")));
        if (b.contains("name")) type.setTypeName(text(b, "name"));
        if (b.contains("percent")) type.setPercent(countField(b, "percent"));
        members.updateMemberType(type);
        return ok();
    }));

    // 金额入参使用元, 交给 Service 前转换为分.
    server.Post("/api/members/:key/recharge", handle([&](const Request& req, const Json& b) {
        auto id = nextId();
        accounts.recharge({id, key(req), money(b, "amount", "充值金额"), now()});
        return Json{{"balance", yuan(accounts.getBalance(key(req)))}, {"rechargeId", id}};
    }));
    server.Get("/api/members/:key/balance", handle([&](const Request& req, const Json&) {
        return Json{{"balance", yuan(accounts.getBalance(key(req)))}};
    }));
    server.Post("/api/purchases", handle([&](const Request&, const Json& b) {
        auto member = text(b, "memberId");
        auto order = purchases.purchaseCourse(nextId(), member, text(b, "courseNum"),
                                              countField(b, "units"), now());
        return Json{{"purchaseId", order.getPurchaseId()}, {"paid", yuan(order.getTotal())},
                    {"balance", yuan(accounts.getBalance(member))}};
    }));

    // 教练, 场地和课程.
    server.Post("/api/coaches", handle([&](const Request&, const Json& b) {
        catalog.addCoach({text(b, "idCard"), text(b, "name"), text(b, "phone"), text(b, "coachId")});
        return ok();
    }));
    server.Put("/api/coaches/:key", handle([&](const Request& req, const Json& b) {
        auto c = catalog.getCoach(key(req));
        if (b.contains("name")) c.setName(text(b, "name"));
        if (b.contains("phone")) c.setPhoneNumber(text(b, "phone"));
        if (b.contains("idCard")) c.setId(text(b, "idCard"));
        catalog.updateCoach(c);
        return ok();
    }));
    server.Post("/api/venues", handle([&](const Request&, const Json& b) {
        catalog.addVenue({text(b, "venueId"), text(b, "name"), countField(b, "capacity")});
        return ok();
    }));
    server.Put("/api/venues/:key", handle([&](const Request& req, const Json& b) {
        auto v = catalog.getVenue(key(req));
        if (b.contains("name")) v.setVenueName(text(b, "name"));
        if (b.contains("capacity")) v.setCapacity(countField(b, "capacity"));
        catalog.updateVenue(v);
        return ok();
    }));
    server.Post("/api/courses", handle([&](const Request&, const Json& b) {
        catalog.addCourse({text(b, "courseNum"), text(b, "name"), text(b, "coachId"),
                           money(b, "price", "课时单价")});
        return ok();
    }));
    server.Put("/api/courses/:key", handle([&](const Request& req, const Json& b) {
        auto c = catalog.getCourse(key(req));
        if (b.contains("name")) c.setCourseName(text(b, "name"));
        if (b.contains("coachId")) c.setCoachId(text(b, "coachId"));
        if (b.contains("price")) c.setCoursePrise(money(b, "price", "课时单价"));
        catalog.updateCourse(c);
        return ok();
    }));

    // 预约和签到时间由服务端生成.
    server.Post("/api/schedules", handle([&](const Request&, const Json& b) {
        auto course = catalog.getCourse(text(b, "courseNum"));
        auto coach = optionalText(b, "coachId").value_or(course.getCoachId());
        auto id = nextId();
        schedules.addSchedule({id, course.getCourseNumber(), coach, text(b, "venueId"),
                               timestamp(text(b, "starts")), timestamp(text(b, "ends")), countField(b, "seats")});
        return Json{{"sessionId", id}};
    }));
    server.Put("/api/schedules/:key", handle([&](const Request& req, const Json& b) {
        auto old = schedules.getSchedule(integer(key(req), "排课号"));
        schedules.updateSchedule({old.getSessionId(), optionalText(b, "courseNum").value_or(old.getCourseNum()),
            optionalText(b, "coachId").value_or(old.getCoachId()), optionalText(b, "venueId").value_or(old.getVenueId()),
            timestamp(optionalText(b, "starts").value_or(old.getStarts())),
            timestamp(optionalText(b, "ends").value_or(old.getEnds())),
            b.contains("seats") ? countField(b, "seats") : old.getSeats()});
        return ok();
    }));
    server.Post("/api/bookings", handle([&](const Request&, const Json& b) {
        auto id = nextId();
        bookings.book({id, text(b, "memberId"), number(b, "sessionId", "排课号"), now()});
        return Json{{"ok", true}, {"bookingId", id}};
    }));
    server.Post("/api/bookings/:key/checkin", handle([&](const Request& req, const Json&) {
        bookings.checkIn({integer(key(req), "预约号"), now()});
        return ok();
    }));
    server.Delete("/api/members/:key", handle([&](const Request& req, const Json&) {
        members.deleteMember(key(req));
        return ok();
    }));
    server.Delete("/api/member-types/:key", handle([&](const Request& req, const Json&) {
        members.deleteMemberType(small(integer(key(req), "类型编号")));
        return ok();
    }));
    server.Delete("/api/coaches/:key", handle([&](const Request& req, const Json&) {
        catalog.deleteCoach(key(req));
        return ok();
    }));
    server.Delete("/api/venues/:key", handle([&](const Request& req, const Json&) {
        catalog.deleteVenue(key(req));
        return ok();
    }));
    server.Delete("/api/courses/:key", handle([&](const Request& req, const Json&) {
        catalog.deleteCourse(key(req));
        return ok();
    }));
    server.Delete("/api/schedules/:key", handle([&](const Request& req, const Json&) {
        schedules.deleteSchedule(integer(key(req), "排课号"));
        return ok();
    }));
    server.Delete("/api/bookings/:key", handle([&](const Request& req, const Json&) {
        bookings.cancelBooking(integer(key(req), "预约号"), now());
        return ok();
    }));

    // 只公开构建后的资源. Vue 路由直接访问或刷新时都返回同一个入口.
    const bool hasWeb = filesystem::is_regular_file("web/dist/index.html");
    if (hasWeb) {
        if (!server.set_mount_point("/assets", "web/dist/assets"))
            throw runtime_error("无法加载前端资源, 请运行 make web");
        server.Get(R"(/(dashboard|login|members|accounts|courses|coaches|schedules|bookings|venues|member-types)?)",
                   [](const Request&, httplib::Response& res) {
            res.set_header("Cache-Control", "no-cache");
            res.set_file_content("web/dist/index.html", "text/html; charset=utf-8");
        });
    }

    server.set_error_handler([](const Request&, httplib::Response& res) {
        if (res.body.empty()) respond(res, res.status, {{"error", "接口不存在或请求无效"}});
    });
    if (!server.bind_to_port("127.0.0.1", port)) throw runtime_error("无法监听端口 " + to_string(port));
    if (hasWeb) cout << "健身房管理系统 http://127.0.0.1:" << port << "/" << endl;
    cout << "GymManager API: http://127.0.0.1:" << port << "/api/health" << endl;
    if (!server.listen_after_bind()) throw runtime_error("HTTP 服务启动失败");
}
