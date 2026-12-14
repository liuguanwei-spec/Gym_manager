# 健身房会员管理系统

Vue 3、Element Plus 和 Vite 构建管理界面，C++17 提供 HTTP 接口并托管网页，数据存储在 SQLite。使用 CMake 3.12 或以上版本、C++17 编译器和 Node.js 22 或 24。

## 本地运行

在项目根目录执行以下命令。首次安装前端依赖需要联网。

```bash
npm --prefix web ci
npm --prefix web run build
./build.sh
./run
```

浏览器打开 [http://127.0.0.1:8080](http://127.0.0.1:8080)。按 Ctrl+C 停止。服务默认仅供本机使用。再次启动只需执行 `./run`。

开发时保持后端运行，在另一个终端执行 `npm --prefix web run dev`，访问 [http://localhost:5173](http://localhost:5173)。Vite 将 /api 请求代理到本机 8080 端口。修改前端后重新运行前端构建即可更新 web/dist。

## 从办卡到签到

1. 在「教练管理」添加教练，「场地管理」录入场地和容量，「课程管理」设置课程默认教练及每课时单价。
2. 在「会员类型与折扣」查看或调整实付比例。普通会员默认 100%，VIP 默认 90%。「会员管理」新增会员后自动生成卡号，初始充值允许为 0。
3. 在会员行点击「账户」进入「充值与购课记录」。先充值再购买课程。例如 VIP 购买 5 课时、每课时 80 元，实付 360 元。总价四舍五入到分，调价不会改变历史实付金额。切换页签查询流水和剩余课时。
4. 在「课程排课」选择课程、教练、场地、起止时间和人数上限。时间以服务端本地时间为准。人数上限不能超过场地容量。教练和场地允许连续排课，时段不能重叠。
5. 点击课表中的「预约」选择会员，或进入「预约与签到」新增预约。允许在课程结束前预约，签到须在上课时段内，不含结束时刻。演示时可以创建已开始且尚未结束的排课。
6. 在「预约与签到」按会员或状态查询，确认签到或取消待签到预约。「数据概览」显示近七天充值和购课金额、近期课表和最新购课记录。

剩余课时等于该会员该课程累计购买量减去签到次数。可预约课时还要扣除待签到的预约数。重复预约、会员时间冲突、超员和重复签到会被拒绝。取消预约或到期未签到会释放占用的课时。有关联记录的资料不能直接删除。

## 数据库

启动脚本使用项目根目录的 `gym.db`。直接运行二进制文件时数据库位于当前工作目录。首次启动会在事务内创建或升级旧版三表数据库。升级前建议备份旧文件。老卡号以 2 开头的归入 VIP，其余归入普通会员。原余额作为期初余额保留，旧系统未记录的充值、购课和课时无法还原。旧课程引用的缺失教练按工号和姓名补录，证件和电话可后续补齐。重复证件、重复编号或无效价格等会使迁移回滚。

[建表脚本](src/database/schema.sql) 包含以下 10 张基本表。另有一个查询视图 `credits` 汇总课时。

| 表名 | 用途 |
| --- | --- |
| member_types | 类型名称和实付百分比 |
| members | 卡号、证件、姓名、电话、类型及余额 |
| coaches | 教练工号和个人资料 |
| courses | 课程号、名称、默认教练及单价 |
| venues | 场地和容量 |
| recharges | 初始充值及后续充值流水 |
| purchases | 购买课时、成交时的单价、实付比例和金额 |
| schedules | 实际授课教练、场地、时间及人数上限 |
| bookings | 会员和排课之间的预约关系 |
| attendance | 每笔预约唯一的签到时间 |

金额以整数分保存。SQLite 触发器将充值入账、购买扣款与流水写入合并在同一条语句内，并在写入时检查排课、预约和签到约束。建表脚本由 CMake 嵌入程序，修改后需重新构建。

## 项目目录

| 路径 | 功能 |
| --- | --- |
| `src/api/` | HTTP 路由、响应和网页托管 |
| `src/services/` | 业务服务和共用校验逻辑 |
| `src/database/` | SQLite 连接、迁移、建表脚本与嵌入模板 |
| `src/third_party/` | SQLite、cpp-httplib、nlohmann/json 源文件 |
| `web/src/views/` | 各业务页面 |
| `web/src/components/` | 通用资料管理和搜索下拉框 |
| `tests/` | 业务层与 HTTP 接口回归测试 |

## C++ 业务层

[ApiServer](src/api/ApiServer.cpp) 解析 HTTP 请求，调用下列服务并将结果或异常转换为 HTTP 响应。服务通过构造函数接收同一个 [GymDatabase](src/database/GymDatabase.cpp) 连接，使用 JSON 传递字段，不依赖 HTTP 请求对象。API 层将同一连接上的操作串行化。

| 服务 | 职责 |
| --- | --- |
| [MemberService](src/services/MemberService.cpp) | 注册与初始充值事务、会员资料、类型与折扣 |
| [AccountService](src/services/AccountService.cpp) | 充值、购课、查询流水及剩余课时 |
| [CourseService](src/services/CourseService.cpp) | 课程、教练、场地资料 |
| [ScheduleService](src/services/ScheduleService.cpp) | 排课、查询课表、删除排课 |
| [BookingService](src/services/BookingService.cpp) | 预约、取消、签到和状态查询 |
| [DashboardService](src/services/DashboardService.cpp) | 首页指标、近七日趋势、近期课表和购课记录 |

例如，购课请求由 `POST /api/purchases` 转交给 `AccountService::purchase`。服务校验课时，读取当前单价和会员实付比例，写入购买记录。SQLite 计算实付金额并通过触发器检查余额和扣款。服务返回实付金额和最新余额。

## 回归测试

[gym_services](tests/service_flow.cpp) 直接调用服务，使用内存数据库验证注册回滚、折扣、扣款和签到，不需要启动服务器。可用 `ctest --test-dir build -R gym_services --output-on-failure` 单独运行。

安装 Python 3（含 SQLite 3.31 或以上）后运行以下命令执行两组测试。[gym_api](tests/api_flow.py) 在临时目录中启动 HTTP 服务并调用 API，覆盖新库、旧库升级和失败回滚。

```bash
./build.sh
ctest --test-dir build --output-on-failure
```
