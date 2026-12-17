#include "Database.h"
#include <stdexcept>
#include <exception>
#include <new>
#include <utility>

Database::Database(const std::string path) 
    :db_(nullptr)
{
    // 通过 &db_ 接收连接指针. 文件不存在时, SQLite 会尝试创建它.
    int result = sqlite3_open(path.c_str(),&db_);

    if (result != SQLITE_OK) {
        // 关闭连接前先复制错误信息, 避免读取已经释放的内存.
        std::string error = sqlite3_errmsg(db_);

        sqlite3_close(db_);
        db_ = nullptr;
        
        throw std::runtime_error("数据库打开失败：" + error);
    }

    // SQLite 每次建立连接时都需要开启外键检查.
    try {
        execute("PRAGMA foreign_keys = ON;");
    } catch (...) {
        // 构造失败时不会调用本类的析构函数, 因此需要手动关闭连接.
        sqlite3_close(db_);
        throw;
    }
}

Database::~Database() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
    }
}
// 返回借用的连接指针, 调用方不要自行关闭连接.
sqlite3* Database::getConnection() const {
    return db_;
}

namespace {
struct QueryData {
    Database::Result rows;
    std::exception_ptr error;
};

// SQLite 每返回一行就调用一次. 回调结束前要复制字段内容.
int collectRow(void* context, int count, char** values, char**) noexcept {
    auto& data = *static_cast<QueryData*>(context);
    try {
        Database::Row row;
        row.reserve(count);
        for (int i = 0; i < count; ++i) {
            if (!values[i]) throw std::runtime_error("查询结果包含 NULL, 请使用 COALESCE");
            row.emplace_back(values[i]);
        }
        data.rows.push_back(std::move(row));
        return 0;
    } catch (...) {
        // 先通知 SQLite 停止查询, 回到 C++ 后再抛出异常.
        data.error = std::current_exception();
        return 1;
    }
}
} // namespace

Database::Result Database::query(const std::string& sql) {
    QueryData data;
    int result = sqlite3_exec(db_, sql.c_str(), collectRow, &data, nullptr);
    if (data.error) std::rethrow_exception(data.error);
    if (result != SQLITE_OK)
        throw std::runtime_error(std::string("SQL查询失败：") + sqlite3_errmsg(db_));
    return std::move(data.rows);
}

void Database::execute(const std::string& sql) {
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("SQL执行失败：") + sqlite3_errmsg(db_));
}

int Database::changes() const {
    return sqlite3_changes(db_);
}

std::string Database::quote(const std::string& value) {
    // sqlite3_mprintf 按 C 字符串读取, 拒绝会导致内容截断的空字符.
    if (value.find('\0') != std::string::npos)
        throw std::invalid_argument("SQL 文本不能包含空字符");

    char* quoted = sqlite3_mprintf("%Q", value.c_str());
    if (!quoted) throw std::bad_alloc();
    try {
        std::string result(quoted);
        sqlite3_free(quoted);
        return result;
    } catch (...) {
        sqlite3_free(quoted);
        throw;
    }
}

// 开始事务
void Database::beginTransaction() {
    execute("BEGIN;");
}

// 提交事务
void Database::commit() {
    execute("COMMIT;");
}

// 回滚事务
void Database::rollback() {
    execute("ROLLBACK;");
}
