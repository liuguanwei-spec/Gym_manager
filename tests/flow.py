"""Drive the actual HTTP API server in isolated working directories."""
from datetime import datetime, timedelta
from pathlib import Path
import json
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request

exe = Path(sys.argv[1]).resolve()


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Server:
    def __init__(self, folder):
        self.port = free_port()
        self.proc = subprocess.Popen([exe, "--port", str(self.port), "--static", ""], cwd=folder,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        for _ in range(100):
            if self.proc.poll() is not None:
                raise RuntimeError(self.proc.stdout.read())
            try:
                self.call("GET", "/api/stats")
                return
            except OSError:
                time.sleep(0.05)
        raise RuntimeError("server did not start")

    def call(self, method, path, body=None, error=None):
        data = None if body is None else json.dumps(body).encode()
        req = urllib.request.Request(f"http://127.0.0.1:{self.port}{path}", data=data, method=method,
                                     headers={"Content-Type": "application/json"})
        try:
            with urllib.request.urlopen(req, timeout=5) as res:
                result = json.load(res)
            assert error is None, f"expected error {error!r}, got {result}"
            return result
        except urllib.error.HTTPError as e:
            message = json.load(e)["error"]
            assert error is not None, f"{method} {path} failed: {message}"
            assert error in message, f"expected {error!r} in {message!r}"
            return message

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.proc.terminate()
        self.proc.wait(timeout=5)


def rows(folder, sql):
    with sqlite3.connect(Path(folder) / "gym.db") as db:
        return db.execute(sql).fetchall()


with tempfile.TemporaryDirectory() as folder, Server(folder) as s:
    post = lambda path, body, **kw: s.call("POST", path, body, **kw)
    s.call("GET", "/api/member-types")
    post("/api/coaches", {"coachId": "H", "idCard": "id1", "name": "王教练", "phone": "123"})
    post("/api/coaches", {"coachId": "G", "idCard": "id2", "name": "李教练", "phone": "321"})
    post("/api/courses", {"courseNum": "C", "name": "力量训练", "coachId": "H", "price": "12.35"})
    post("/api/venues", {"venueId": "A", "name": "一号厅", "capacity": 2})
    post("/api/venues", {"venueId": "B", "name": "二号厅", "capacity": 3})
    post("/api/member-types", {"typeId": 3, "name": "学生", "percent": 80})
    a = post("/api/members", {"typeId": 2, "idCard": "m1", "name": "O'Neil", "phone": "111", "initial": "0"})["memberId"]
    b = post("/api/members", {"typeId": 3, "idCard": "m2", "name": "小李", "phone": "222", "initial": "100"})["memberId"]
    assert rows(folder, "SELECT count(*) FROM sqlite_master WHERE type='table'") == [(10,)]
    post("/api/members", {"typeId": 1, "idCard": "", "name": "x", "phone": "1"}, error="身份证号不能为空")
    post("/api/members", {"typeId": 1, "idCard": "m1", "name": "x", "phone": "1"}, error="重复")
    post("/api/courses", {"courseNum": "D", "name": "x", "coachId": "H", "price": "1.234"}, error="两位小数")

    s.call("PUT", f"/api/members/{a}", {"phone": "999"})
    s.call("PUT", "/api/member-types/3", {"percent": 85})
    s.call("PUT", "/api/members/nope", {"phone": "1"}, error="编号不存在")
    assert rows(folder, "SELECT id,name,phone FROM members WHERE id='m1'") == [("m1", "O'Neil", "999")]
    assert rows(folder, "SELECT name,percent FROM member_types WHERE typeId=3") == [("学生", 85)]
    assert [m["memberId"] for m in s.call("GET", "/api/members?q=O'Ne")] == [a]

    post("/api/purchases", {"memberId": a, "courseNum": "C", "units": 1}, error="余额不足")
    assert rows(folder, "SELECT count(*) FROM purchases") == [(0,)]
    assert post(f"/api/members/{a}/recharge", {"amount": 100})["balance"] == 100
    assert post("/api/purchases", {"memberId": a, "courseNum": "C", "units": 1}) == {"paid": 11.12, "balance": 88.88}
    post("/api/purchases", {"memberId": b, "courseNum": "C", "units": 2})
    assert rows(folder, "SELECT balance FROM members ORDER BY id") == [(8888,), (7900,)]
    assert len(s.call("GET", "/api/recharges")) == 2
    assert len(s.call("GET", f"/api/purchases?memberId={b}")) == 1
    stats = s.call("GET", "/api/stats")
    assert (stats["members"], stats["revenue"], stats["recharged"]) == (2, 32.12, 200)

    assert len(stats["daily"]) == 7
    assert sum(d["sales"] for d in stats["daily"]) == 32.12
    assert sum(d["deposits"] for d in stats["daily"]) == 200

    now = datetime.now()
    start, end, later = [(now + timedelta(minutes=i)).strftime("%Y-%m-%d %H:%M") for i in (-30, 30, 90)]
    plan = lambda coach, venue, st, en, seats, **kw: post("/api/schedules", {
        "courseNum": "C", "coachId": coach, "venueId": venue, "starts": st, "ends": en, "seats": seats}, **kw)
    s1 = plan("", "A", start, end, 1)["sessionId"]
    s2 = plan("", "A", end, later, 2)["sessionId"]
    for coach, venue, seats, msg in [("H", "B", 1, "教练时间冲突"), ("G", "A", 1, "场地时间冲突"),
                                     ("G", "B", 4, "超过场地容量")]:
        plan(coach, venue, start, end, seats, error=msg)
    plan("", "A", "2030-02-30 12:00", "2030-03-01 12:00", 1, error="无效")
    s.call("PUT", "/api/venues/A", {"capacity": 1}, error="容量低于")

    def booking(member, session):
        return next(x["bookingId"] for x in s.call("GET", f"/api/bookings?memberId={member}")
                    if x["sessionId"] == session)

    post("/api/bookings", {"memberId": a, "sessionId": s2})
    post(f"/api/bookings/{booking(a, s2)}/checkin", {}, error="尚未到")
    post("/api/bookings", {"memberId": a, "sessionId": s1}, error="课时不足")
    s.call("DELETE", f"/api/bookings/{booking(a, s2)}")
    post("/api/bookings", {"memberId": a, "sessionId": s1})
    assert rows(folder, "SELECT remaining,reserved,available FROM credits WHERE purchased=1") == [(1, 1, 0)]
    post("/api/bookings", {"memberId": a, "sessionId": s1}, error="重复预约")
    post("/api/bookings", {"memberId": b, "sessionId": s1}, error="人数已满")
    post(f"/api/bookings/{booking(a, s1)}/checkin", {})
    post(f"/api/bookings/{booking(a, s1)}/checkin", {}, error="重复核销")
    s.call("DELETE", f"/api/bookings/{booking(a, s1)}", error="无可取消")
    assert rows(folder, "SELECT remaining,reserved,available FROM credits WHERE purchased=1") == [(0, 0, 0)]
    assert s.call("GET", f"/api/bookings?memberId={a}")[0]["status"] == "已签到"
    s.call("DELETE", f"/api/schedules/{s1}", error="引用")
    s.call("DELETE", f"/api/schedules/{s2}")
    s.call("DELETE", "/api/coaches/H", error="引用")
    s.call("DELETE", "/api/coaches/G")
    assert not rows(folder, "PRAGMA foreign_key_check")

with tempfile.TemporaryDirectory() as folder:
    with sqlite3.connect(Path(folder) / "gym.db") as db:
        db.executescript("""
        CREATE TABLE members(memberId TEXT,id TEXT,name TEXT,phone TEXT,balance REAL);
        CREATE TABLE courses(name TEXT,coachName TEXT,coachId TEXT,courseNum TEXT,price REAL);
        CREATE TABLE coaches(id TEXT,name TEXT,phone TEXT,coachId TEXT);
        INSERT INTO members VALUES('20000001','X','赵','123',12.34);
        INSERT INTO members SELECT * FROM members;
        INSERT INTO courses VALUES('拳击','王','H','C',10.99);
        """)
    failed = subprocess.run([exe, "--port", str(free_port())], cwd=folder, capture_output=True, timeout=10)
    assert failed.returncode == 1, failed
    assert rows(folder, "SELECT count(*) FROM members") == [(2,)]
    with sqlite3.connect(Path(folder) / "gym.db") as db:
        db.execute("DELETE FROM members WHERE rowid=2")
    with Server(folder):
        pass
    with Server(folder) as s:
        assert s.call("GET", "/api/members")[0]["balance"] == 12.34
    assert rows(folder, "SELECT memberId,typeId,balance FROM members") == [("20000001", 2, 1234)]
    assert rows(folder, "SELECT price FROM courses JOIN coaches USING(coachId)") == [(1099,)]
    assert not rows(folder, "PRAGMA foreign_key_check")

print("all API flow checks passed")
