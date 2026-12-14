#pragma once
#include "GymDatabase.h"
#include <mutex>
#include <string>

namespace httplib { class Server; }

// 基于 cpp-httplib 的 REST API 服务。所有业务规则由 schema.sql 中的约束与触发器保证，
// 本类只负责参数校验、SQL 调用与 JSON 序列化。
class ApiServer {
public:
    ApiServer() = default;
    // 阻塞运行；staticDir 存在时同时托管前端构建产物
    bool run(const std::string& host, int port, const std::string& staticDir);

private:
    GymDatabase db;
    std::mutex lock; // SQLite 连接为单连接，串行化所有请求
    void routes(httplib::Server& server);
};
