"""Drive the actual console in isolated working directories."""
from datetime import datetime, timedelta
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()


def run(*inputs, error=False, startup_failure=False):
    result = subprocess.run([exe], cwd=folder, text=True, capture_output=True,
                            input="\n".join(map(str, inputs))+"\n", timeout=10)
    out = result.stdout + result.stderr
    assert result.returncode == int(startup_failure), out
    if not error:
        assert "操作失败" not in out, out
    return out


def rows(sql):
    with sqlite3.connect(Path(folder)/"gym.db") as db:
        return db.execute(sql).fetchall()


with tempfile.TemporaryDirectory() as folder:
    run(3,1,"H","id1","王教练","123",1,"G","id2","李教练","321",0,
        2,1,"C","力量训练","H","12.35",0,
        5,1,"A","一号厅",2,1,"B","二号厅",3,0,
        4,1,3,"学生",80,0,
        1,1,2,"m1","O'Neil","111",0,1,3,"m2","小李","222",100,0,0)
    assert rows("SELECT count(*) FROM sqlite_master WHERE type='table'")==[(10,)]
    (a,), (b,) = rows("SELECT memberId FROM members ORDER BY id")
    run(1,4,a,"","","","999",0,4,4,3,"",85,0,0)
    assert rows("SELECT id,name,phone FROM members WHERE id='m1'")==[("m1","O'Neil","999")]
    assert rows("SELECT name,percent FROM member_types WHERE typeId=3")==[("学生",85)]
    assert "余额不足" in run(6,2,a,"C",1,error=True)
    assert rows("SELECT count(*) FROM purchases")==[(0,)]
    run(6,1,a,100,2,a,"C",1,2,b,"C",2,3,"",4,a,5,b,0,0)
    assert rows("SELECT balance FROM members ORDER BY id")==[(8888,),(7900,)]
    assert rows("SELECT count(*) FROM recharges")==[(2,)]
    now = datetime.now()
    start,end,later = [(now+timedelta(minutes=i)).strftime("%Y-%m-%d %H:%M") for i in (-30,30,90)]
    run(7,1,"C","","A",start,end,1,1,"C","","A",end,later,2,2,0,0)
    for coach,venue,seats,msg in [("H","B",1,"教练时间冲突"),("G","A",1,"场地时间冲突"),
                                  ("G","B",4,"超过场地容量")]:
        assert msg in run(7,1,"C",coach,venue,start,end,seats,error=True)
    assert "日期或时间无效" in run(7,1,"C","","A","2030-02-30 12:00",error=True)
    assert "容量低于" in run(5,4,"A","一号厅",1,error=True)
    run(8,1,a,2)
    assert "尚未到" in run(8,4,a,2,error=True)
    assert "课时不足" in run(8,1,a,1,error=True)
    run(8,3,a,2,1,a,1)
    assert rows("SELECT remaining,reserved,available FROM credits WHERE purchased=1")==[(1,1,0)]
    assert "重复预约" in run(8,1,a,1,error=True)
    assert "人数已满" in run(8,1,b,1,error=True)
    run(8,4,a,1,2,"",0,0)
    assert "重复核销" in run(8,4,a,1,error=True)
    assert "无可取消" in run(8,3,a,1,error=True)
    assert rows("SELECT remaining,reserved,available FROM credits WHERE purchased=1")==[(0,0,0)]
    assert not rows("PRAGMA foreign_key_check")

with tempfile.TemporaryDirectory() as folder:
    with sqlite3.connect(Path(folder)/"gym.db") as db:
        db.executescript("""
        CREATE TABLE members(memberId TEXT,id TEXT,name TEXT,phone TEXT,balance REAL);
        CREATE TABLE courses(name TEXT,coachName TEXT,coachId TEXT,courseNum TEXT,price REAL);
        CREATE TABLE coaches(id TEXT,name TEXT,phone TEXT,coachId TEXT);
        INSERT INTO members VALUES('20000001','X','赵','123',12.34);
        INSERT INTO members SELECT * FROM members;
        INSERT INTO courses VALUES('拳击','王','H','C',10.99);
        """)
    run(0,startup_failure=True)
    assert rows("SELECT count(*) FROM members")==[(2,)]
    with sqlite3.connect(Path(folder)/"gym.db") as db:
        db.execute("DELETE FROM members WHERE rowid=2")
    run(0)
    run(0)
    assert rows("SELECT memberId,typeId,balance FROM members")==[("20000001",2,1234)]
    assert rows("SELECT price FROM courses JOIN coaches USING(coachId)")==[(1099,)]
    assert not rows("PRAGMA foreign_key_check")
