# GymManager HTTP API

在项目根目录执行 `make run` 启动本地服务. 默认只监听 `127.0.0.1:8080`, 数据存入工作目录中的 `gym.db`.
也可用 `./build/main 8090 demo.db` 指定端口和文件. 按 Ctrl+C 退出.

- `make test` 运行 Repository 和 Service 测试.
- `make test-api` 用 Python 3 标准库启动临时服务并执行 HTTP 测试, 不写入项目数据库.
- 前端开发服务器应代理 `/api` 到本机 8080 端口. 仅供本机开发.
- 请求体使用 JSON 对象. 成功返回 200, 列表直接返回数组. 错误返回 `{"error":"提示信息"}`.
- 金额使用元, 最多两位小数. 数据库以分保存. 时间为服务端本地时间, 排课接收 YYYY-MM-DD HH:mm 或 YYYY-MM-DD HH:mm:ss.
- PUT 仅传需要修改的字段. 流水号, 排课号和预约号由服务端生成.

## 认证

首次使用前在终端运行 `make admin`. 登录后客户端必须保留并发送服务端返回的 HttpOnly Cookie. 未登录访问管理接口返回 HTTP 401.

| 方法 | 路径 | 用途 |
| --- | --- | --- |
| GET | /api/auth/me | 返回 role (guest 或 admin) 和 username |
| POST | /api/auth/login | JSON 字段 username, password. 成功创建 8 小时会话 |
| POST | /api/auth/logout | 发送空对象 {}, 撤销当前会话 |

访客可读取 health, member-types, coaches, courses, venues 和 schedules. 访客看不到会员人数, 教练手机号或身份证号. 业务写操作和其他查询仅管理员可用.

## 基础资料

以下资源均支持 GET 和 POST. 在资源路径后加 `/{编号}` 可用 PUT 修改, DELETE 删除. 除排课外, GET 可传 `?q=关键词`.

| 路径 | 编号 | POST 字段 |
| --- | --- | --- |
| /api/member-types | typeId | typeId, name, percent (90 表示九折) |
| /api/members | memberId | name, phone, idCard, typeId, 可选 memberId 和 initial (初始充值) |
| /api/coaches | coachId | coachId, name, phone, idCard |
| /api/venues | venueId | venueId, name, capacity |
| /api/courses | courseNum | courseNum, name, coachId, price |
| /api/schedules | sessionId | courseNum, venueId, starts, ends, seats, 可选 coachId (默认课程教练) |

## 业务操作

| 方法 | 路径 | 参数或用途 |
| --- | --- | --- |
| GET | /api/health | 服务状态 |
| GET | /api/stats | 仪表盘和近七日统计 |
| GET | /api/members/{memberId}/balance | 余额 |
| POST | /api/members/{memberId}/recharge | amount |
| POST | /api/purchases | memberId, courseNum, units |
| GET | /api/recharges | 充值记录 |
| GET | /api/purchases | 购课记录 |
| GET | /api/credits | 总课时, 已签到, 剩余, 已预约和可预约课时 |
| GET | /api/bookings | 预约和签到状态 |
| POST | /api/bookings | memberId, sessionId |
| DELETE | /api/bookings/{bookingId} | 开课前取消 |
| POST | /api/bookings/{bookingId}/checkin | 上课期间签到, 发送空对象 {} |

充值, 购课, 课时和预约列表均支持 `?memberId=M001`. 签到和交易时间由服务端生成.

## 示例

以下写操作需要先登录, 可在终端使用临时 Cookie 文件. 示例不会把密码直接写入命令行参数.

```sh
jar=$(mktemp)
python3 -c 'import json,getpass; print(json.dumps(dict(username=getpass.getpass("用户名: "), password=getpass.getpass("密码: "))))' | curl -c "$jar" -H 'Content-Type: application/json' -d @- http://127.0.0.1:8080/api/auth/login
```

```sh
curl http://127.0.0.1:8080/api/health
curl -b "$jar" -H 'Content-Type: application/json' -d '{"typeId":1,"name":"普通","percent":100}' http://127.0.0.1:8080/api/member-types
curl -b "$jar" -H 'Content-Type: application/json' -d '{"name":"张三","idCard":"001","phone":"13800000000","typeId":1,"initial":"50.00"}' http://127.0.0.1:8080/api/members
curl -b "$jar" http://127.0.0.1:8080/api/members
curl -b "$jar" -H 'Content-Type: application/json' -d '{}' http://127.0.0.1:8080/api/auth/logout
rm "$jar"
```
