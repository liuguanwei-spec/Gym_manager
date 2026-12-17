#include "Schema.h"

void Schema::initialize(Database& db) {
    // 把建表和建索引放在同一事务中, 避免失败后只创建了一部分表.
    db.beginTransaction();
    try {
        // 金额统一用分, 时间统一用 YYYY-MM-DD HH:MM:SS.
        // STRICT 让 SQLite 检查写入值的类型, CHECK 进一步限制取值范围.
        db.execute(R"(
            CREATE TABLE IF NOT EXISTS admin (
                admin_id INTEGER PRIMARY KEY,
                username TEXT NOT NULL UNIQUE,
                password_hash TEXT NOT NULL,
                created_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))
            ) STRICT;

            -- 会员类型: percent 表示实付百分比, 90 表示九折, 100 表示原价.
            CREATE TABLE IF NOT EXISTS member_type (
                type_id INTEGER PRIMARY KEY,
                type_name TEXT NOT NULL UNIQUE,
                percent INTEGER NOT NULL CHECK(percent BETWEEN 1 AND 100)
            ) STRICT;

            -- 会员: member_id 标识会员, type_id 关联会员类型, 新会员余额默认为零.
            CREATE TABLE IF NOT EXISTS member (
                member_id TEXT PRIMARY KEY,
                id TEXT NOT NULL UNIQUE,
                name TEXT NOT NULL,
                phone_number TEXT NOT NULL UNIQUE,
                type_id INTEGER NOT NULL REFERENCES member_type(type_id),
                balance INTEGER NOT NULL DEFAULT 0 CHECK(balance >= 0)
            ) STRICT;

            -- 教练: 与会员一样, 直接保存从 Person 继承的身份, 姓名和手机号.
            CREATE TABLE IF NOT EXISTS coach (
                coach_id TEXT PRIMARY KEY,
                id TEXT NOT NULL UNIQUE,
                name TEXT NOT NULL,
                phone_number TEXT NOT NULL UNIQUE
            ) STRICT;

            -- 场地: capacity 是场地可容纳的总人数.
            CREATE TABLE IF NOT EXISTS venue (
                venue_id TEXT PRIMARY KEY,
                venue_name TEXT NOT NULL,
                capacity INTEGER NOT NULL CHECK(capacity > 0)
            ) STRICT;

            -- 课程: 记录课程单价和关联教练, 具体上课时间由排课表保存.
            CREATE TABLE IF NOT EXISTS course (
                course_number TEXT PRIMARY KEY,
                course_name TEXT NOT NULL,
                coach_id TEXT NOT NULL REFERENCES coach(coach_id),
                course_price INTEGER NOT NULL CHECK(course_price BETWEEN 0 AND 999999999)
            ) STRICT;

            -- 充值: 每笔充值单独记录, 余额更新需由业务层在同一事务内完成.
            CREATE TABLE IF NOT EXISTS recharge (
                recharge_id INTEGER PRIMARY KEY,
                member_id TEXT NOT NULL REFERENCES member(member_id),
                amount INTEGER NOT NULL CHECK(amount > 0),
                create_time TEXT NOT NULL
            ) STRICT;

            -- 保存购买时的单价和折扣, 避免改价影响历史账单.
            CREATE TABLE IF NOT EXISTS purchase (
                purchase_id INTEGER PRIMARY KEY,
                member_id TEXT NOT NULL REFERENCES member(member_id),
                course_number TEXT NOT NULL REFERENCES course(course_number),
                create_time TEXT NOT NULL,
                units INTEGER NOT NULL CHECK(units BETWEEN 1 AND 10000),
                price INTEGER NOT NULL CHECK(price >= 0),
                percent INTEGER NOT NULL CHECK(percent BETWEEN 1 AND 100),
                total INTEGER NOT NULL CHECK(total >= 0)
            ) STRICT;

            -- 排课: seats 是本场预约上限. 统一时间格式后可按字符串比较起止时间.
            CREATE TABLE IF NOT EXISTS schedule (
                session_id INTEGER PRIMARY KEY,
                course_number TEXT NOT NULL REFERENCES course(course_number),
                coach_id TEXT NOT NULL REFERENCES coach(coach_id),
                venue_id TEXT NOT NULL REFERENCES venue(venue_id),
                start_time TEXT NOT NULL,
                end_time TEXT NOT NULL,
                seats INTEGER NOT NULL CHECK(seats >= 0),
                CHECK(start_time < end_time)
            ) STRICT;

            -- 预约: 联合唯一约束防止同一会员重复预约同一场课.
            CREATE TABLE IF NOT EXISTS booking (
                booking_id INTEGER PRIMARY KEY,
                member_id TEXT NOT NULL REFERENCES member(member_id),
                session_id INTEGER NOT NULL REFERENCES schedule(session_id),
                created TEXT NOT NULL,
                UNIQUE(member_id, session_id)
            ) STRICT;

            -- 每笔预约最多签到一次, 签到必须指定已有的预约编号.
            -- WITHOUT ROWID 让 booking_id 直接作为主键, 省略编号时不会自动生成.
            CREATE TABLE IF NOT EXISTS attendance (
                booking_id INTEGER PRIMARY KEY REFERENCES booking(booking_id),
                checked TEXT NOT NULL
            ) STRICT, WITHOUT ROWID;

            -- 按会员查充值和购课记录, 按教练或场地查排课, 按场次统计预约人数.
            CREATE INDEX IF NOT EXISTS idx_recharge_member ON recharge(member_id, create_time);
            CREATE INDEX IF NOT EXISTS idx_purchase_member ON purchase(member_id, course_number);
            CREATE INDEX IF NOT EXISTS idx_schedule_coach ON schedule(coach_id, start_time);
            CREATE INDEX IF NOT EXISTS idx_schedule_venue ON schedule(venue_id, start_time);
            CREATE INDEX IF NOT EXISTS idx_booking_session ON booking(session_id);
        )");
        db.commit();
    } catch (...) {
        // 部分错误会让 SQLite 自动回滚. 仅在事务仍然有效时手动回滚.
        if (!sqlite3_get_autocommit(db.getConnection())) {
            db.rollback();
        }
        throw;
    }
}
