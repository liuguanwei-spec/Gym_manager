#pragma once
#include "repositories/AdminRepository.h"
#include <chrono>
#include <unordered_map>

class AuthService {
    using Clock = std::chrono::steady_clock;
    struct Session {
        std::string username;
        Clock::time_point expires;
    };
    AdminRepository admins_;
    std::unordered_map<std::string, Session> sessions_;
    int failures_ = 0;
    Clock::time_point retryAfter_{};
public:
    static constexpr int lifetime = 8 * 60 * 60;
    // 使用指定数据库初始化管理员仓库.
    explicit AuthService(Database& db) : admins_(db) {}
    void createAdmin(const std::string& name, const std::string& password);
    std::string login(const std::string& name, const std::string& password);
    std::string currentUser(const std::string& token);
    void logout(const std::string& token);
};
