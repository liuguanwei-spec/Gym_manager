#pragma once

#include <string>
#include <vector>
#include "sqlite3.h"

class Database {
private:
    sqlite3* db_;
public:
    explicit Database(const std::string path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator = (const Database&) = delete;

    sqlite3* getConnection() const;

    using Row = std::vector<std::string>;
    using Result = std::vector<Row>;

    // 查询结果按 SELECT 列顺序保存. 可空列应先用 COALESCE 指定默认值.
    Result query(const std::string& sql);
    void execute(const std::string& sql);
    int changes() const;

    // 将文本转为带单引号的 SQL 字面量, 仅用于数据值.
    static std::string quote(const std::string& value);

    void beginTransaction();
    void commit();
    void rollback();

};
