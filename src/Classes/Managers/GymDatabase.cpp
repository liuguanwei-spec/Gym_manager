#include "GymDatabase.h"
#include "schema.h"
#include <stdexcept>

void GymDatabase::fail() {
    switch (sqlite3_extended_errcode(db.get())) {
        case SQLITE_CONSTRAINT_PRIMARYKEY:
        case SQLITE_CONSTRAINT_UNIQUE:
            throw std::runtime_error("编号、证件号或唯一名称重复");
        case SQLITE_CONSTRAINT_FOREIGNKEY:
            throw std::runtime_error("关联编号不存在，或记录已被引用，无法删除");
        case SQLITE_CONSTRAINT_CHECK:
            throw std::runtime_error("数值超出范围，请检查金额、折扣、课时或人数");
        default:
            throw std::runtime_error(sqlite3_errmsg(db.get()));
    }
}

void GymDatabase::script(const char* sql) {
    if (sqlite3_exec(db.get(), sql, nullptr, nullptr, nullptr) != SQLITE_OK) fail();
}

void GymDatabase::each(const std::string& sql, const Row& params, const Visitor& visit) {
    sqlite3_stmt* raw = nullptr;
    if (sqlite3_prepare_v2(db.get(), sql.c_str(), -1, &raw, nullptr) != SQLITE_OK) fail();
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(raw, sqlite3_finalize);
    if (sqlite3_bind_parameter_count(raw) != static_cast<int>(params.size()))
        throw std::logic_error("SQL 参数数量不匹配");
    int index = 1;
    for (const auto& value : params) {
        if (sqlite3_bind_text(raw, index++, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) fail();
    }
    int status;
    while ((status = sqlite3_step(raw)) == SQLITE_ROW) visit(raw);
    if (status != SQLITE_DONE) fail();
}

GymDatabase::Rows GymDatabase::query(const std::string& sql, const Row& params) {
    Rows rows;
    each(sql, params, [&rows](sqlite3_stmt* stmt) {
        Row row;
        for (int col = 0; col < sqlite3_column_count(stmt); ++col) {
            auto value = sqlite3_column_text(stmt, col);
            row.emplace_back(value ? reinterpret_cast<const char*>(value) : "");
        }
        rows.push_back(std::move(row));
    });
    return rows;
}

void GymDatabase::change(const std::string& sql, const Row& params, const std::string& missing) {
    query(sql, params);
    if (!sqlite3_changes(db.get())) throw std::runtime_error(missing);
}

GymDatabase::GymDatabase() {
    sqlite3* raw = nullptr;
    int status = sqlite3_open("gym.db", &raw);
    db.reset(raw);
    if (status != SQLITE_OK) fail();
    sqlite3_busy_timeout(raw, 3000);
    script("PRAGMA foreign_keys=ON; BEGIN IMMEDIATE;");
    auto version = query("PRAGMA user_version")[0][0];
    if (version == "0") {
        bool legacy = !query("SELECT 1 FROM sqlite_master WHERE type='table' AND name='members'").empty();
        if (legacy) script("ALTER TABLE members RENAME TO old_members;"
                           "ALTER TABLE coaches RENAME TO old_coaches;"
                           "ALTER TABLE courses RENAME TO old_courses;");
        script(schema);
        if (legacy) migrate();
    } else if (version != "1") {
        throw std::runtime_error("不支持此数据库版本");
    }
    script("COMMIT");
}

// 原系统允许课程直接填写教练工号，补录缺失教练，保留原卡号及期初余额。
void GymDatabase::migrate() {
    script(R"SQL(
        INSERT INTO members SELECT memberId,id,name,phone,
            CASE substr(memberId,1,1) WHEN '2' THEN 2 ELSE 1 END,round(balance*100)
            FROM old_members;
        INSERT INTO coaches SELECT coachId,id,name,phone FROM old_coaches;
        INSERT INTO coaches SELECT coachId,NULL,min(coachName),'' FROM old_courses
            WHERE coachId NOT IN (SELECT coachId FROM coaches) GROUP BY coachId;
        INSERT INTO courses SELECT courseNum,name,coachId,round(price*100) FROM old_courses;
        DROP TABLE old_courses;
        DROP TABLE old_members;
        DROP TABLE old_coaches;
    )SQL");
}

std::string GymDatabase::registerMember(const Row& fields, const std::string& initial) {
    script("BEGIN IMMEDIATE");
    try {
        auto card = query(R"SQL(
            INSERT INTO members(memberId,typeId,id,name,phone)
            VALUES(?1 || printf('%07d',abs(random()%10000000)),?1,?2,?3,?4)
            RETURNING memberId
        )SQL", fields)[0][0];
        if (initial != "0")
            change("INSERT INTO recharges(memberId,amount) VALUES(?,?)", {card, initial});
        script("COMMIT");
        return card;
    } catch (...) {
        script("ROLLBACK");
        throw;
    }
}
