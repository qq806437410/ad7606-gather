cmake_minimum_required(VERSION 3.10)
project(adc_system)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED) 
pkg_check_modules(LIBGPIOD REQUIRED libgpiod)

add_executable(adc_system
    src/main.cpp
    src/AD7606App.cpp
    src/easylog/easylogging++.cc
    src/base64/base64.cpp
    src/network/network_helper_service.cpp 
    src/network/tcp_server.cpp
    src/protocol/receive.cpp
    src/protocol/Encoder.cpp
    # 添加其他源文件...
)

target_include_directories(adc_system
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src  
    ${CMAKE_CURRENT_SOURCE_DIR}/src/easylog
    ${CMAKE_CURRENT_SOURCE_DIR}/src/network
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_SOURCE_DIR}/src/base64
    ${CMAKE_CURRENT_SOURCE_DIR}/src/globaldefine
    ${LIBGPIOD_INCLUDE_DIRS}
    # 添加其他头文件目录...
)

target_link_libraries(adc_system
    PRIVATE
    pthread
    ${LIBGPIOD_LIBRARIES}
    m
    # 添加其他需要链接的库...
)