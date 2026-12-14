#pragma once
#include "sqlite3.h"
#include <memory>
#include <string>
#include <vector>

class GymDatabase {
public:
    using Row = std::vector<std::string>;
    using Rows = std::vector<Row>;
    GymDatabase();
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
