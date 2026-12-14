#pragma once
#include "database/GymDatabase.h"
#include "json.hpp"
#include <stdexcept>
#include <string>

class NotFound : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// 服务共享同一个数据库连接。所有字段名与 SQL 片段均由服务内部定义。
class Service {
protected:
    using Json = nlohmann::json;
    using Row = GymDatabase::Row;
    GymDatabase& db;
    explicit Service(GymDatabase& database) : db(database) {}

    struct Directory {
        std::string table, key, list, filter, order;
    };
    Json rows(const std::string& sql, const Row& params = {});
    Json search(const Directory& directory, const std::string& keyword);
    void require(const Directory& directory, const std::string& key);
    Json remove(const Directory& directory, const std::string& key);

    static const std::string NOW;
    static std::string text(const Json& body, const char* key, const std::string& label, bool optional = false);
    static std::string number(const Json& body, const char* key, const std::string& label, bool optional = false);
    static std::string money(const Json& body, const char* key, const std::string& label,
                             bool allowZero = false, bool optional = false);
    static std::string timestamp(const Json& body, const char* key, const std::string& label);
};
