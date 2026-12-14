CREATE TABLE member_types(
    typeId INTEGER PRIMARY KEY CHECK(typeId BETWEEN 1 AND 9999),
    name TEXT NOT NULL UNIQUE,
    percent INTEGER NOT NULL CHECK(percent BETWEEN 1 AND 100)
);
INSERT INTO member_types VALUES(1,'普通会员',100),(2,'VIP会员',90);

CREATE TABLE members(
    memberId TEXT PRIMARY KEY NOT NULL,
    id TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL,
    phone TEXT NOT NULL,
    typeId INTEGER NOT NULL REFERENCES member_types,
    balance INTEGER NOT NULL DEFAULT 0 CHECK(balance BETWEEN 0 AND 999999999999)
);
CREATE TABLE coaches(
    coachId TEXT PRIMARY KEY NOT NULL,
    id TEXT UNIQUE,
    name TEXT NOT NULL,
    phone TEXT NOT NULL
);
CREATE TABLE courses(
    courseNum TEXT PRIMARY KEY NOT NULL,
    name TEXT NOT NULL,
    coachId TEXT NOT NULL REFERENCES coaches,
    price INTEGER NOT NULL CHECK(price BETWEEN 1 AND 999999999)
);
CREATE TABLE venues(
    venueId TEXT PRIMARY KEY NOT NULL,
    name TEXT NOT NULL UNIQUE,
    capacity INTEGER NOT NULL CHECK(capacity BETWEEN 1 AND 100000)
);
CREATE TABLE recharges(
    rechargeId INTEGER PRIMARY KEY,
    memberId TEXT NOT NULL REFERENCES members,
    amount INTEGER NOT NULL CHECK(amount BETWEEN 1 AND 999999999999),
    created TEXT NOT NULL DEFAULT(datetime('now','localtime'))
);
CREATE TABLE purchases(
    purchaseId INTEGER PRIMARY KEY,
    memberId TEXT NOT NULL REFERENCES members,
    courseNum TEXT NOT NULL REFERENCES courses,
    units INTEGER NOT NULL CHECK(units BETWEEN 1 AND 10000),
    price INTEGER NOT NULL,
    percent INTEGER NOT NULL,
    total INTEGER GENERATED ALWAYS AS ((price*units*percent+50)/100) STORED CHECK(total>0),
    created TEXT NOT NULL DEFAULT(datetime('now','localtime'))
);
CREATE TABLE schedules(
    sessionId INTEGER PRIMARY KEY,
    courseNum TEXT NOT NULL REFERENCES courses,
    coachId TEXT NOT NULL REFERENCES coaches,
    venueId TEXT NOT NULL REFERENCES venues,
    starts TEXT NOT NULL,
    ends TEXT NOT NULL CHECK(ends>starts),
    seats INTEGER NOT NULL CHECK(seats>0)
);
CREATE TABLE bookings(
    bookingId INTEGER PRIMARY KEY,
    memberId TEXT NOT NULL REFERENCES members,
    sessionId INTEGER NOT NULL REFERENCES schedules,
    created TEXT NOT NULL DEFAULT(datetime('now','localtime')),
    UNIQUE(memberId,sessionId)
);
CREATE TABLE attendance(
    bookingId INTEGER PRIMARY KEY REFERENCES bookings,
    checked TEXT NOT NULL DEFAULT(datetime('now','localtime'))
);
CREATE INDEX by_session ON bookings(sessionId);
CREATE INDEX by_course ON purchases(memberId,courseNum);
CREATE INDEX coach_time ON schedules(coachId,starts);
CREATE INDEX venue_time ON schedules(venueId,starts);

-- 通过购课、预约和签到记录计算课时。未签到且已结束的预约自动释放。
CREATE VIEW credits AS
WITH bought AS (
    SELECT memberId,courseNum,sum(units) AS purchased FROM purchases GROUP BY memberId,courseNum
), usage AS (
    SELECT memberId,courseNum,count(a.bookingId) AS used,
           sum(a.bookingId IS NULL AND ends>strftime('%Y-%m-%d %H:%M','now','localtime')) AS pending
    FROM bookings b JOIN schedules USING(sessionId) LEFT JOIN attendance a USING(bookingId)
    GROUP BY memberId,courseNum
)
SELECT memberId,courseNum,purchased,ifnull(used,0) AS attended,
       purchased-ifnull(used,0) AS remaining,ifnull(pending,0) AS reserved,
       purchased-ifnull(used,0)-ifnull(pending,0) AS available
FROM bought LEFT JOIN usage USING(memberId,courseNum);

CREATE TRIGGER deposit AFTER INSERT ON recharges BEGIN
    UPDATE members SET balance=balance+new.amount WHERE memberId=new.memberId;
END;
CREATE TRIGGER charge AFTER INSERT ON purchases BEGIN
    SELECT CASE WHEN new.total>(SELECT balance FROM members WHERE memberId=new.memberId)
        THEN raise(ABORT,'余额不足，购课失败') END;
    UPDATE members SET balance=balance-new.total WHERE memberId=new.memberId;
END;
CREATE TRIGGER venue_limit BEFORE UPDATE OF capacity ON venues BEGIN
    SELECT CASE WHEN EXISTS(SELECT 1 FROM schedules WHERE venueId=new.venueId AND seats>new.capacity
        AND ends>strftime('%Y-%m-%d %H:%M','now','localtime'))
        THEN raise(ABORT,'容量低于现有排课人数上限') END;
END;
CREATE TRIGGER plan BEFORE INSERT ON schedules BEGIN
    SELECT CASE
        WHEN new.starts>=new.ends THEN raise(ABORT,'结束时间必须晚于开始时间')
        WHEN new.ends<=strftime('%Y-%m-%d %H:%M','now','localtime') THEN raise(ABORT,'该时段已结束')
        WHEN new.seats>(SELECT capacity FROM venues WHERE venueId=new.venueId)
            THEN raise(ABORT,'预约上限超过场地容量')
        WHEN EXISTS(SELECT 1 FROM schedules WHERE coachId=new.coachId AND starts<new.ends AND ends>new.starts)
            THEN raise(ABORT,'教练时间冲突')
        WHEN EXISTS(SELECT 1 FROM schedules WHERE venueId=new.venueId AND starts<new.ends AND ends>new.starts)
            THEN raise(ABORT,'场地时间冲突')
    END;
END;
CREATE TRIGGER reserve BEFORE INSERT ON bookings BEGIN
    SELECT CASE
        WHEN ends<=strftime('%Y-%m-%d %H:%M','now','localtime') THEN raise(ABORT,'课程已结束')
        WHEN EXISTS(SELECT 1 FROM bookings WHERE memberId=new.memberId AND sessionId=new.sessionId)
            THEN raise(ABORT,'请勿重复预约')
        WHEN (SELECT count(*) FROM bookings WHERE sessionId=new.sessionId)>=seats
            THEN raise(ABORT,'预约人数已满')
        WHEN NOT EXISTS(SELECT 1 FROM credits WHERE memberId=new.memberId AND courseNum=s.courseNum AND available>0)
            THEN raise(ABORT,'可预约课时不足')
        WHEN EXISTS(SELECT 1 FROM bookings JOIN schedules USING(sessionId)
                    WHERE memberId=new.memberId AND starts<s.ends AND ends>s.starts)
            THEN raise(ABORT,'会员预约时间冲突')
    END FROM schedules s WHERE sessionId=new.sessionId;
END;
CREATE TRIGGER checkin BEFORE INSERT ON attendance BEGIN
    SELECT CASE
        WHEN EXISTS(SELECT 1 FROM attendance WHERE bookingId=new.bookingId) THEN raise(ABORT,'已签到，不能重复核销')
        WHEN starts>strftime('%Y-%m-%d %H:%M','now','localtime') THEN raise(ABORT,'尚未到上课时间')
        WHEN ends<=strftime('%Y-%m-%d %H:%M','now','localtime') THEN raise(ABORT,'课程已结束')
    END FROM bookings JOIN schedules USING(sessionId) WHERE bookingId=new.bookingId;
END;
PRAGMA user_version=1;
