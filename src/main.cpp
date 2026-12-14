#include "Classes/UI/ConsoleUI.h"
#include <iostream>

int main() {
    try {
        ConsoleUI ui;
        ui.showMainMenu();
    } catch (const std::exception& error) {
        std::cerr << "系统启动失败，数据库未更新。" << error.what() << '\n';
        return 1;
    }
}
