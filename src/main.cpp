#include "Classes/Server/ApiServer.h"
#include <cstring>
#include <iostream>
#include <string>

// 用法: main [--host 127.0.0.1] [--port 8080] [--static web/dist]
int main(int argc, char** argv) {
    std::string host = "0.0.0.0";
    int port = 8080;
    std::string staticDir = "web/dist";
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--host")) host = argv[i + 1];
        else if (!std::strcmp(argv[i], "--port")) port = std::stoi(argv[i + 1]);
        else if (!std::strcmp(argv[i], "--static")) staticDir = argv[i + 1];
        else {
            std::cerr << "未知参数: " << argv[i] << '\n';
            return 2;
        }
    }
    try {
        ApiServer server;
        if (!server.run(host, port, staticDir)) {
            std::cerr << "无法监听 " << host << ':' << port << "，端口可能已被占用\n";
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "系统启动失败，数据库未更新。" << error.what() << '\n';
        return 1;
    }
}
