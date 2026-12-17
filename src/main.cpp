#include "api/ApiServer.h"
#include "services/AuthService.h"
#include "database/Schema.h"
#include <iostream>

int main(int argc, char** argv) {
    try {
        // 密码只从标准输入读取. 允许测试指定独立数据库文件.
        if ((argc == 3 || argc == 4) && std::string(argv[1]) == "--create-admin") {
            Database db(argc == 4 ? argv[3] : "gym.db");
            Schema::initialize(db);
            std::string password;
            if (!std::getline(std::cin, password)) throw std::invalid_argument("未读取到密码");
            AuthService(db).createAdmin(argv[2], password);
            std::cout << "管理员创建成功\n";
            return 0;
        }
        // 默认使用项目根目录的 gym.db. 可通过命令行指定端口和测试数据库.
        std::string portText = argc > 1 ? argv[1] : "8080";
        std::size_t used = 0;
        int port = std::stoi(portText, &used);
        if (used != portText.size() || port < 1 || port > 65535 || argc > 3)
            throw std::invalid_argument("用法: ./build/main [端口] [数据库路径]");
        Database db(argc > 2 ? argv[2] : "gym.db");
        Schema::initialize(db);
        ApiServer(db).run(port);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
