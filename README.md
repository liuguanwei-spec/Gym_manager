# GymManagerNew

C++23 + SQLite 后端, Vue 3 + Element Plus 前端. 使用 Clang, Make, Node.js, npm, Python 3 和 OpenSSL 3.2+ (需要 Argon2id). macOS 可用 `brew install openssl@3` 安装.

## 管理员与访客

首次使用在项目目录运行 `make admin`, 按提示输入账号和密码两次确认 (密码 4 至 256 字节, 输入时不显示). 没有默认密码. 再次执行可创建其他管理员, 不覆盖已有账号.
已有 gym.db 会自动增加 admin 表, 原有业务表保留. 该命令默认使用项目根目录的 gym.db.
若使用其他数据库, 可在对应目录运行创建程序或使用 `./build/main --create-admin 用户名 数据库路径` 从标准输入读取一行密码, 避免在终端明文输入.

进入首页可直接浏览课程, 教练, 场地, 排课和会员折扣. 右上角登录后可使用管理功能和数据概览. 点击退出登录可返回访客首页.
会话有效期 8 小时, 重启服务后需要重新登录. 连续 5 次验证失败后本机暂停登录 30 秒.

## 启动

在项目根目录运行 `make run`. 首次运行会安装锁文件中的依赖并构建前端.
打开 http://127.0.0.1:8080/ , 使用 Ctrl+C 停止. 页面和接口共用一个本机端口.
若端口被占用, 执行 `make all web` 后用 `./build/main 8090 gym.db` 指定端口.
数据库默认在当前目录的 gym.db. 仅供本机使用, 不要公开部署 HTTP 服务.

空库可先添加会员类型, 再注册会员. 添加教练和场地后创建课程, 为会员充值购课, 排课并预约.
开课前可取消预约, 上课期间可签到, 每次签到核销一个课时.

## 开发和测试

- `make all` 编译后端. `make web` 构建前端. `make clean` 清理后端构建目录.
- 开发时保持后端在 8080 运行, 另开终端执行 `make dev`, 使用 Vite 输出的地址热更新页面.
- `make test` 测试 Repository 和 Service.
- `make test-api` 使用 Python 3 测试 HTTP 业务流程.
- `make test-web` 使用本机 Google Chrome 无头测试访客访问, 登录, 管理业务和退出登录. 测试使用临时数据库.
- [API 文档](API.md)
