#include "ApiServer.h"
#include "httplib.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>

namespace {
using namespace std;
using json = nlohmann::json;

string param(const httplib::Request& req, const char* key) {
    auto value = req.get_param_value(key);
    auto first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}
}

void ApiServer::routes(httplib::Server& server) {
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

    server.Get("/api/members", handle([this](auto& req, auto&) {
        return memberService.listMembers(param(req, "q"));
    }));
    server.Delete("/api/members/:key", handle([this](auto& req, auto&) {
        return memberService.removeMember(req.path_params.at("key"));
    }));
    server.Get("/api/member-types", handle([this](auto& req, auto&) {
        return memberService.listTypes(param(req, "q"));
    }));
    server.Delete("/api/member-types/:key", handle([this](auto& req, auto&) {
        return memberService.removeType(req.path_params.at("key"));
    }));
    server.Post("/api/members", handle([this](auto&, auto& body) {
        return memberService.registerMember(body);
    }));
    server.Put("/api/members/:key", handle([this](auto& req, auto& body) {
        return memberService.updateMember(req.path_params.at("key"), body);
    }));
    server.Post("/api/member-types", handle([this](auto&, auto& body) {
        return memberService.createType(body);
    }));
    server.Put("/api/member-types/:key", handle([this](auto& req, auto& body) {
        return memberService.updateType(req.path_params.at("key"), body);
    }));

    server.Get("/api/courses", handle([this](auto& req, auto&) {
        return courseService.listCourses(param(req, "q"));
    }));
    server.Delete("/api/courses/:key", handle([this](auto& req, auto&) {
        return courseService.removeCourse(req.path_params.at("key"));
    }));
    server.Get("/api/coaches", handle([this](auto& req, auto&) {
        return courseService.listCoaches(param(req, "q"));
    }));
    server.Delete("/api/coaches/:key", handle([this](auto& req, auto&) {
        return courseService.removeCoach(req.path_params.at("key"));
    }));
    server.Get("/api/venues", handle([this](auto& req, auto&) {
        return courseService.listVenues(param(req, "q"));
    }));
    server.Delete("/api/venues/:key", handle([this](auto& req, auto&) {
        return courseService.removeVenue(req.path_params.at("key"));
    }));
    server.Post("/api/courses", handle([this](auto&, auto& body) {
        return courseService.createCourse(body);
    }));
    server.Put("/api/courses/:key", handle([this](auto& req, auto& body) {
        return courseService.updateCourse(req.path_params.at("key"), body);
    }));
    server.Post("/api/coaches", handle([this](auto&, auto& body) {
        return courseService.createCoach(body);
    }));
    server.Put("/api/coaches/:key", handle([this](auto& req, auto& body) {
        return courseService.updateCoach(req.path_params.at("key"), body);
    }));
    server.Post("/api/venues", handle([this](auto&, auto& body) {
        return courseService.createVenue(body);
    }));
    server.Put("/api/venues/:key", handle([this](auto& req, auto& body) {
        return courseService.updateVenue(req.path_params.at("key"), body);
    }));

    server.Post("/api/members/:key/recharge", handle([this](auto& req, auto& body) {
        return accountService.recharge(req.path_params.at("key"), body);
    }));
    server.Post("/api/purchases", handle([this](auto&, auto& body) {
        return accountService.purchase(body);
    }));
    server.Get("/api/purchases", handle([this](auto& req, auto&) {
        return accountService.purchases(param(req, "memberId"));
    }));
    server.Get("/api/recharges", handle([this](auto& req, auto&) {
        return accountService.recharges(param(req, "memberId"));
    }));
    server.Get("/api/credits", handle([this](auto& req, auto&) {
        return accountService.credits(param(req, "memberId"));
    }));

    server.Get("/api/schedules", handle([this](auto&, auto&) {
        return scheduleService.list();
    }));
    server.Post("/api/schedules", handle([this](auto&, auto& body) {
        return scheduleService.create(body);
    }));
    server.Delete("/api/schedules/:key", handle([this](auto& req, auto&) {
        return scheduleService.cancel(req.path_params.at("key"));
    }));

    server.Get("/api/bookings", handle([this](auto& req, auto&) {
        return bookingService.list(param(req, "memberId"));
    }));
    server.Post("/api/bookings", handle([this](auto&, auto& body) {
        return bookingService.reserve(body);
    }));
    server.Delete("/api/bookings/:key", handle([this](auto& req, auto&) {
        return bookingService.cancel(req.path_params.at("key"));
    }));
    server.Post("/api/bookings/:key/checkin", handle([this](auto& req, auto&) {
        return bookingService.checkIn(req.path_params.at("key"));
    }));

    server.Get("/api/stats", handle([this](auto&, auto&) {
        return dashboardService.stats();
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
