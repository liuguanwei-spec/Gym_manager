#pragma once
#include "services/MemberService.h"
#include "services/CourseService.h"
#include "services/AccountService.h"
#include "services/ScheduleService.h"
#include "services/BookingService.h"
#include "services/DashboardService.h"
#include <mutex>
#include <string>

namespace httplib { class Server; }

// HTTP 适配层，负责路由、请求解析和错误响应。
class ApiServer {
public:
    ApiServer() = default;
    // 阻塞运行；staticDir 存在时同时托管前端构建产物
    bool run(const std::string& host, int port, const std::string& staticDir);

private:
    GymDatabase db;
    MemberService memberService{db};
    CourseService courseService{db};
    AccountService accountService{db};
    ScheduleService scheduleService{db};
    BookingService bookingService{db};
    DashboardService dashboardService{db};
    std::mutex lock; // SQLite 连接为单连接，串行化所有请求
    void routes(httplib::Server& server);
};
