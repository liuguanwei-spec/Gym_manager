#pragma once
#include <string>

// 仅用于认证, 不把密码摘要序列化到 API 响应.
struct Admin {
    std::string username;
    std::string passwordHash;
};
