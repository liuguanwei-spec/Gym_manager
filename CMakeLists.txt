cmake_minimum_required(VERSION 3.10.0)
project(Gym_Vip_mannage_sys VERSION 0.1.0 LANGUAGES C CXX)

if(MSVC)
    add_compile_options(/utf-8)
endif()

file(GLOB_RECURSE SRC_LIST "src/*.cpp" "src/*.c")

include_directories(
    src/Classes/Entities
    src/Classes/Managers
    src/Classes/UI
)

add_executable(main ${SRC_LIST})

