"""使用独立端口和临时数据库测试 HTTP 接口."""
import datetime as dt
import http.client
import json
import socket
import subprocess
import sys
import tempfile
import time
import secrets
import sqlite3

cookie = ""
credentials = dict(username="tester", password=secrets.token_hex(20))


def call(method, path, body=None, status=200):
    global cookie
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
    try:
        payload = json.dumps(body) if body is not None else None
        conn.request(method, "/api/" + path, payload, {"Content-Type": "application/json", "Cookie": cookie})
        response = conn.getresponse()
        data = json.loads(response.read())
        session = response.getheader("Set-Cookie")
        if session:
            assert "HttpOnly" in session and "SameSite=Strict" in session
            cookie = session.split(";")[0]
        assert response.status == status, (method, path, response.status, data)
        if status >= 400:
            assert data["error"]
        return data
    finally:
        conn.close()


def test_flow():
    global cookie
    assert call("GET", "auth/me")["role"] == "guest"
    for path in ["members", "purchases", "recharges", "stats", "credits", "bookings", "members/M1/balance"]:
        call("GET", path, status=401)
    for path in ["member-types", "coaches", "courses", "schedules", "venues"]:
        call("GET", path)
        call("POST", path, {}, 401)
        call("PUT", path + "/1", {}, 401)
        call("DELETE", path + "/1", status=401)
    call("POST", "auth/login", dict(username="tester", password="incorrect"), 401)
    assert call("POST", "auth/login", credentials)["role"] == "admin"
    assert call("GET", "auth/me")["username"] == "tester"
    call("GET", "missing", status=404)
    call("POST", "members", [], 400)
    call("POST", "member-types", dict(typeId=1, name="普通", percent=100))
    call("PUT", "member-types/1", dict(percent=90))
    member = call("POST", "members", dict(idCard="A", phone="111", name="张三", typeId=1, initial="10.05"))
    card = member["memberId"]
    call("PUT", "members/" + card, dict(name="O'Neil"))
    assert call("GET", "members?q=Neil")[0]["balance"] == 10.05
    assert call("GET", "member-types")[0]["memberCount"] == 1
    call("POST", "members/" + card + "/recharge", dict(amount="0.001"), 400)
    call("POST", "members/" + card + "/recharge", dict(amount="20.00"))
    assert len(call("GET", "recharges?memberId=" + card)) == 2
    call("POST", "coaches", dict(idCard="B", name="教练", phone="222", coachId="C"))
    call("PUT", "coaches/C", dict(name="教练甲"))
    call("POST", "venues", dict(venueId="V", name="一号厅", capacity=5))
    call("PUT", "venues/V", dict(capacity=6))
    call("POST", "courses", dict(courseNum="K", coachId="C", name="瑜伽", price=5))
    call("PUT", "courses/K", dict(price="5.05"))
    assert call("GET", "coaches")[0]["courseCount"] == 1
    assert call("GET", "courses")[0]["coachName"] == "教练甲"
    assert call("GET", "venues")[0]["capacity"] == 6
    call("POST", "purchases", dict(memberId=card, courseNum="K", units=100), 400)
    order = call("POST", "purchases", dict(memberId=card, courseNum="K", units=2))
    assert order["paid"] == 9.09 and order["balance"] == 20.96
    assert call("GET", "members/" + card + "/balance")["balance"] == 20.96
    assert len(call("GET", "purchases")) == 1
    assert not call("GET", "purchases?memberId=other")
    start = dt.datetime.now().replace(microsecond=0) + dt.timedelta(seconds=4)
    session = dict(courseNum="K", venueId="V", seats=1, starts=str(start),
                   ends=str(start + dt.timedelta(minutes=30)))
    sid = call("POST", "schedules", session)["sessionId"]
    call("POST", "schedules", session, 400)
    call("PUT", "schedules/" + str(sid), dict(seats=2))
    reservation = dict(memberId=card, sessionId=sid)
    bid = call("POST", "bookings", reservation)["bookingId"]
    call("DELETE", "bookings/" + str(bid))
    bid = call("POST", "bookings", reservation)["bookingId"]
    call("POST", "bookings", reservation, 400)
    assert call("GET", "credits")[0]["available"] == 1
    assert call("GET", "schedules")[0]["booked"] == 1
    stats = call("GET", "stats")
    assert stats["revenue"] == 9.09 and len(stats["daily"]) == 7 and stats["pendingBookings"] == 1
    path = "bookings/" + str(bid) + "/checkin"
    call("POST", path, dict(checked=str(start)), 400)
    time.sleep(max(0, start.timestamp() - time.time() + 0.1))
    call("POST", path)
    call("POST", path, status=400)
    assert call("GET", "credits?memberId=" + card)[0]["remaining"] == 1
    assert call("GET", "bookings")[0]["status"] == "已签到"
    call("DELETE", "venues/V", status=409)
    assert call("GET", "coaches")[0]["phone"] == "222"
    old = cookie
    call("POST", "auth/logout", {})
    cookie = old
    call("GET", "members", status=401)
    assert call("GET", "auth/me")["role"] == "guest"
    assert "memberCount" not in call("GET", "member-types")[0]
    assert set(call("GET", "coaches")[0]) == {"coachId", "name", "courseCount"}
    assert not call("GET", "coaches?q=222")
    print("访客访问, 管理员登录, 字段隐藏和退出失效测试通过")


with tempfile.TemporaryDirectory() as root:
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    subprocess.run([sys.argv[1], "--create-admin", "tester", root + "/test.db"],
                   input=credentials["password"] + "\n", text=True, check=True)
    with sqlite3.connect(root + "/test.db") as db:
        saved = db.execute("SELECT password_hash FROM admin").fetchone()[0]
        assert saved.startswith("argon2id-v1$") and credentials["password"] not in saved
    server = subprocess.Popen([sys.argv[1], str(port), root + "/test.db"])
    try:
        for _ in range(100):
            if server.poll() is not None:
                raise RuntimeError("服务启动失败")
            try:
                call("GET", "health")
                break
            except ConnectionRefusedError:
                time.sleep(0.05)
        else:
            raise TimeoutError("服务启动超时")
        test_flow()
        print("HTTP API 业务流程测试通过")
    finally:
        server.terminate()
        server.wait(timeout=5)
