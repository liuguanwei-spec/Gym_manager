#pragma once
#include "sqlite3.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

class GymDatabase {
public:
    using Row = std::vector<std::string>;
    using Rows = std::vector<Row>;
    using Visitor = std::function<void(sqlite3_stmt*)>;
    GymDatabase();
    // 逐行访问结果，可读取列名与原始类型（供 JSON 接口使用）
    void each(const std::string& sql, const Row& params, const Visitor& visit);
    Rows query(const std::string& sql, const Row& params = {});
    void change(const std::string& sql, const Row& params,
                const std::string& missing = "编号不存在");
    std::string registerMember(const Row& fields, const std::string& initial);
private:
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db{nullptr, sqlite3_close};
    void script(const char* sql);
    void migrate();
    [[noreturn]] void fail();
};
