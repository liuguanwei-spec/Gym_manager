cmake_minimum_required(VERSION 3.10.0)
project(Gym_Vip_mannage_sys VERSION 0.1.0 LANGUAGES C CXX)

# 设置 C / C++ 标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 导出 compile_commands.json 供 IDE / clangd 智能提示使用
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 单配置生成器（macOS / Linux）默认采用 Debug 构建以生成完整调试符号
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type (Debug, Release, RelWithDebInfo, MinSizeRel)" FORCE)
endif()

find_package(Threads REQUIRED)

# 将 SQLite3 单独编译为静态库，加快增量构建并隔离第三方 C 代码编译选项
add_library(sqlite3_lib STATIC src/sqlite3.c)
target_include_directories(sqlite3_lib PUBLIC src)
target_link_libraries(sqlite3_lib PUBLIC Threads::Threads ${CMAKE_DL_LIBS})

add_executable(main
    src/main.cpp
    src/Classes/Managers/GymDatabase.cpp
    src/Classes/Server/ApiServer.cpp
)
target_include_directories(main PRIVATE src/Classes/Managers "${CMAKE_CURRENT_BINARY_DIR}")
# 第三方单头文件库（cpp-httplib / nlohmann::json），作为 SYSTEM 引入以屏蔽其内部告警
target_include_directories(main SYSTEM PRIVATE src/third_party)

target_compile_options(main PRIVATE -Wall -Wextra)

target_link_libraries(main PRIVATE sqlite3_lib)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/schema.sql)
file(READ src/schema.sql GYM_SCHEMA)
configure_file(src/schema.h.in schema.h @ONLY)

include(CTest)
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME gym_api COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/flow.py" $<TARGET_FILE:main>)
    endif()
endif()
