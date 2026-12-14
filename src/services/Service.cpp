#include "Service.h"
#include <ctime>
#include <iomanip>
#include <sstream>

using namespace std;
using json = nlohmann::json;

const string Service::NOW = "strftime('%Y-%m-%d %H:%M','now','localtime')";

static string trim(const string& s) {
    auto first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

string Service::text(const json& body, const char* key, const string& label, bool optional) {
    string s;
    if (body.contains(key) && !body[key].is_null())
        s = trim(body[key].is_string() ? body[key].get<string>() : body[key].dump());
    if (s.empty() && !optional) throw runtime_error(label + "不能为空");
    return s;
}

static bool digits(const string& s) {
    return !s.empty() && s.find_first_not_of("0123456789") == string::npos;
}

string Service::number(const json& body, const char* key, const string& label, bool optional) {
    auto s = text(body, key, label, optional);
    if (s.empty()) return s;
    if (!digits(s) || s.size() > 9 || stoi(s) == 0) throw runtime_error(label + "必须为正整数");
    return to_string(stoi(s));
}

// 元 → 分（字符串），最多两位小数
string Service::money(const json& body, const char* key, const string& label,
                      bool allowZero, bool optional) {
    auto s = text(body, key, label, optional);
    if (s.empty()) return s;
    auto dot = s.find('.');
    auto whole = s.substr(0, dot);
    string fraction = dot == string::npos ? "00" : s.substr(dot + 1);
    if (!digits(whole) || whole.size() > 10 || !digits(fraction) || fraction.size() > 2)
        throw runtime_error(label + "最多保留两位小数，整数部分最多十位");
    if (fraction.size() == 1) fraction += '0';
    auto cents = stoll(whole + fraction);
    if (!allowZero && cents == 0) throw runtime_error(label + "必须大于零");
    return to_string(cents);
}

string Service::timestamp(const json& body, const char* key, const string& label) {
    auto s = text(body, key, label);
    tm t{};
    t.tm_isdst = -1;
    istringstream input(s);
    const char* format = "%Y-%m-%d %H:%M";
    input >> get_time(&t, format);
    char buf[32]{};
    if (input.fail() || mktime(&t) == -1 || !strftime(buf, sizeof(buf), format, &t) || s != buf)
        throw runtime_error(label + "无效，格式应为 YYYY-MM-DD HH:MM");
    return s;
}

json Service::rows(const string& sql, const Row& params) {
    json out = json::array();
    db.each(sql, params, [&out](sqlite3_stmt* s) {
        json row = json::object();
        for (int col = 0; col < sqlite3_column_count(s); ++col) {
            string name = sqlite3_column_name(s, col);
            switch (sqlite3_column_type(s, col)) {
                case SQLITE_INTEGER: row[name] = sqlite3_column_int64(s, col); break;
                case SQLITE_FLOAT:   row[name] = sqlite3_column_double(s, col); break;
                case SQLITE_NULL:    row[name] = nullptr; break;
                default: row[name] = reinterpret_cast<const char*>(sqlite3_column_text(s, col));
            }
        }
        out.push_back(std::move(row));
    });
    return out;
}

json Service::search(const Directory& d, const string& keyword) {
    string sql = d.list;
    istringstream fields(d.filter);
    string field;
    bool first = true;
    while (getline(fields, field, ',')) {
        sql += first ? " WHERE " : " OR ";
        sql += "instr(" + field + ",?1)>0";
        first = false;
    }
    return rows(sql + " ORDER BY " + d.order, {keyword});
}

void Service::require(const Directory& d, const string& key) {
    if (db.query("SELECT 1 FROM " + d.table + " WHERE " + d.key + "=?", {key}).empty())
        throw NotFound("编号不存在");
}

json Service::remove(const Directory& d, const string& key) {
    require(d, key);
    db.change("DELETE FROM " + d.table + " WHERE " + d.key + "=?", {key});
    return json{{"ok", true}};
}
