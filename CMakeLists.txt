cmake_minimum_required(VERSION 3.20)
project(CppSocketTutorial LANGUAGES CXX)

# 全项目统一使用 C++20。
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 暴露公共头目录。
include_directories(${CMAKE_SOURCE_DIR}/include)

# 自动收集 lessons 下所有示例并逐个生成可执行文件。
file(GLOB LESSON_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/lessons/*.cpp)
foreach(src ${LESSON_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_executable(${name} ${src})
    # Windows 下 WinSock 需要链接 ws2_32。
    target_link_libraries(${name} PRIVATE ws2_32)
endforeach()
