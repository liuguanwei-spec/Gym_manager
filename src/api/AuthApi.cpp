#include "AuthApi.h"
#include "httplib.h"
#include <set>
#include <sstream>

namespace {
const std::string cookieName = "gym_session=";

std::string token(const httplib::Request& req) {
    std::istringstream cookies(req.get_header_value("Cookie"));
    std::string item;
    while (std::getline(cookies, item, ';')) {
        item = api::trim(item);
        if (item.starts_with(cookieName)) return item.substr(cookieName.size());
    }
    return {};
}
} // namespace

bool AuthApi::isAdmin(const httplib::Request& req) {
    return !service_.currentUser(token(req)).empty();
}

bool AuthApi::allowed(const httplib::Request& req) {
    // 公开接口使用白名单, 新的业务接口默认需要管理员登录.
    static const std::set<std::string> publicReads = {
        "/api/health", "/api/auth/me", "/api/coaches", "/api/courses",
        "/api/member-types", "/api/schedules", "/api/venues"
    };
    if (req.method == "GET" && publicReads.contains(req.path)) return true;
    if (req.method == "POST" && (req.path == "/api/auth/login" || req.path == "/api/auth/logout"))
        return true;
    return isAdmin(req);
}

api::Json AuthApi::process(const httplib::Request& req, httplib::Response& res, const api::Json& body) {
    const auto previous = token(req);
    auto name = service_.currentUser(previous);
    const std::string flags = "; Path=/api; HttpOnly; SameSite=Strict; Max-Age=";
    if (req.path == "/api/auth/login") {
        name = api::text(body, "username");
        auto password = body.value("password", std::string());
        if (name.size() > 64 || password.size() > 256)
            throw std::invalid_argument("用户名或密码过长");
        auto session = service_.login(name, password);
        if (session.empty()) {
            res.status = 401;
            return {{"error", "用户名或密码错误"}};
        }
        service_.logout(previous);
        res.set_header("Set-Cookie", cookieName + session + flags + std::to_string(AuthService::lifetime));
    } else if (req.path == "/api/auth/logout") {
        service_.logout(previous);
        res.set_header("Set-Cookie", cookieName + flags + "0");
        name.clear();
    }
    return {{"role", name.empty() ? "guest" : "admin"}, {"username", name}};
}
