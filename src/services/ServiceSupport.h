#pragma once

#include "database/Database.h"
#include <optional>
#include <stdexcept>
#include <utility>

namespace service {
// 条件不满足时抛出带指定提示的异常.
inline void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// 取出可选值, 值不存在时抛出带指定提示的异常.
template<class T>
T required(std::optional<T> value, const char* message) {
    require(value.has_value(), message);
    return std::move(*value);
}

void checkText(const std::string& value, const char* message);
void checkTime(const std::string& time);

// 在检查余额, 余位或冲突之前取得写锁, 避免两个连接同时通过检查.
class Transaction {
    Database& db_;
    bool active_ = true;

public:
    explicit Transaction(Database& db);
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    ~Transaction();
    void commit();
};
} // namespace service
