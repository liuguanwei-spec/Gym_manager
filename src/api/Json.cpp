#include "Json.h"
#include <charconv>
#include <stdexcept>

namespace api {
using namespace std;

string trim(const string& s) {
    auto first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

string text(const Json& body, const char* key) {
    auto it = body.find(key);
    if (it == body.end() || it->is_null()) return "";
    if (it->is_number()) return it->dump();
    if (!it->is_string()) throw runtime_error(string(key) + " 格式错误");
    auto value = trim(it->get<string>());
    if (value.find('\0') != string::npos) throw runtime_error("输入包含无效字符");
    return value;
}

optional<string> optionalText(const Json& body, const char* key) {
    auto value = text(body, key);
    if (value.empty()) return nullopt;
    return value;
}

int64_t integer(const string& value, const string& label) {
    int64_t result{};
    auto end = value.data() + value.size();
    auto parsed = from_chars(value.data(), end, result);
    if (parsed.ec != errc{} || parsed.ptr != end || result <= 0)
        throw runtime_error(label + "必须为正整数");
    return result;
}

int64_t number(const Json& body, const char* key, const char* label) {
    return integer(text(body, key), label);
}

// 用十进制字符串解析元, 业务层和数据库始终使用整数分.
optional<int64_t> optionalMoney(const Json& body, const char* key, const char* label) {
    auto value = optionalText(body, key);
    if (!value) return nullopt;
    auto dot = value->find('.');
    auto whole = value->substr(0, dot);
    auto fraction = dot == string::npos ? "00" : value->substr(dot + 1);
    if (whole.empty() || whole.size() > 10 || fraction.empty() || fraction.size() > 2 ||
        (whole + fraction).find_first_not_of("0123456789") != string::npos)
        throw runtime_error(string(label) + "最多保留两位小数，整数部分最多十位");
    if (fraction.size() == 1) fraction += '0';
    return stoll(whole + fraction);
}

int64_t money(const Json& body, const char* key, const char* label) {
    auto value = optionalMoney(body, key, label);
    if (!value) throw runtime_error(string(label) + "不能为空");
    return *value;
}
}
