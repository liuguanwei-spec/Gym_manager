#include "ServiceSupport.h"
#include <chrono>

namespace service {
// 检查必填文本是否为空或全是空白字符.
void checkText(const std::string& value, const char* message) {
    require(value.find_first_not_of(" \t\r\n") != std::string::npos, message);
}

// 统一使用本地时间 YYYY-MM-DD HH:MM:SS, 以便直接比较时间字符串.
// 校验本地日期和时间是否有效.
void checkTime(const std::string& time) {
    const std::string pattern = "0000-00-00 00:00:00";
    require(time.size() == pattern.size(), "时间格式应为 YYYY-MM-DD HH:MM:SS");
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        require(pattern[i] == '0' ? time[i] >= '0' && time[i] <= '9' : time[i] == pattern[i],
                "时间格式错误");
    }
    using namespace std::chrono;
    const auto date = year(std::stoi(time.substr(0, 4))) / std::stoi(time.substr(5, 2))
                      / std::stoi(time.substr(8, 2));
    require(date.ok() && time.substr(11, 2) < "24" && time.substr(14, 2) < "60"
            && time.substr(17, 2) < "60", "日期或时间无效");
}

// 开启事务并取得数据库写锁.
Transaction::Transaction(Database& db) : db_(db) {
    db_.execute("BEGIN IMMEDIATE;");
}

// 离开作用域时回滚尚未提交的事务.
Transaction::~Transaction() {
    // 异常退出时回滚. 析构函数不能再抛出异常.
    auto* connection = db_.getConnection();
    if (active_ && !sqlite3_get_autocommit(connection)) {
        sqlite3_exec(connection, "ROLLBACK;", nullptr, nullptr, nullptr);
    }
}

// 提交事务并取消自动回滚.
void Transaction::commit() {
    db_.commit();
    active_ = false;
}
} // namespace service
