cmake_minimum_required(VERSION 3.16)
project(orcabox VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wno-unused-parameter)

# 平台相关：Windows 需链接 winsock 与线程
if(WIN32)
    set(PLATFORM_LIBS ws2_32)
else()
    set(PLATFORM_LIBS)
endif()
find_package(Threads REQUIRED)

# 公共头文件目录（对外暴露）
include_directories(${CMAKE_SOURCE_DIR}/include)

# ============================================================================
# 命令源文件：每新增一个命令文件，在下方追加一行（对应 cmd/cmd_list.h 登记）
# ============================================================================
set(ORCABOX_CMD_SRCS
    cmd/cmd_echo.cpp
    cmd/cmd_status.cpp
    cmd/cmd_logset.cpp
    cmd/cmd_logdump.cpp
    cmd/cmd_capa.cpp
    cmd/cmd_capsum.cpp
    cmd/cmd_opts.cpp
)

# ---- 通用库（可复用的抽象层）----
add_library(orcabox_common STATIC
    src/common/Logger.cpp
)
target_include_directories(orcabox_common PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(orcabox_common PUBLIC ${PLATFORM_LIBS})

# ---- socket 工具层 ----
add_library(orcabox_net STATIC
    src/net/Socket.cpp
)
target_include_directories(orcabox_net PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(orcabox_net PUBLIC orcabox_common)

# ---- 命令框架 ----
add_library(orcabox_cmd STATIC
    src/cmd/CommandShell.cpp
    src/cmd/CmdServer.cpp
)
target_include_directories(orcabox_cmd PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(orcabox_cmd PUBLIC orcabox_common orcabox_net)

# ---- 能力集 ----
add_library(orcabox_capability STATIC
    src/capability/Capability.cpp
)
target_include_directories(orcabox_capability PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(orcabox_capability PUBLIC orcabox_common)

# ---- 主程序入口 ----
add_executable(orcabox
    app/main.cpp
    ${ORCABOX_CMD_SRCS}
)
target_include_directories(orcabox PRIVATE ${CMAKE_SOURCE_DIR}/cmd)
target_link_libraries(orcabox PRIVATE
    orcabox_common orcabox_cmd orcabox_net orcabox_capability ${THREADS_LIBRARIES})

# ---- 命令客户端（独立工具，用于跨终端发命令）----
add_executable(orcabox_cli src/cmd/CmdClient.cpp)
target_link_libraries(orcabox_cli PRIVATE orcabox_common orcabox_net ${THREADS_LIBRARIES})

enable_testing()
add_test(NAME orcabox COMMAND orcabox)

# ============================================================================
# 安装到 publish 发布目录
#   默认 publish 在源码根目录；可用 -DORCABOX_INSTALL_PREFIX=... 覆盖。
#   构建并安装：cmake --install build --prefix publish
# ============================================================================
if(NOT DEFINED ORCABOX_INSTALL_PREFIX)
    set(ORCABOX_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/publish")
endif()
set(ORCABOX_INSTALL_PREFIX "${ORCABOX_INSTALL_PREFIX}"
    CACHE STRING "orcabox 发布目录" FORCE)

# 可执行文件
install(TARGETS orcabox orcabox_cli
    RUNTIME DESTINATION bin
)

# 静态库
install(TARGETS orcabox_common orcabox_cmd orcabox_net orcabox_capability
    ARCHIVE DESTINATION lib
)

# 公共头文件（对外接口）
install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/orcabox
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# 文档与脚本
install(FILES
    ${CMAKE_SOURCE_DIR}/README.md
    DESTINATION .
)
install(PROGRAMS
    ${CMAKE_SOURCE_DIR}/run.sh
    ${CMAKE_SOURCE_DIR}/autobuild.sh
    ${CMAKE_SOURCE_DIR}/cli_env.sh
    DESTINATION .
)