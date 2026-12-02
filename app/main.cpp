// main.cpp - orcabox 程序入口
//
// 功能：
//   1. 自动测试各抽象层（错误码/日志/命令/socket/能力集）
//   2. 启动后台心跳线程（模拟嵌入式多线程环境）
//   3. 启动命令服务器（Unix socket），供其他终端注入命令
//   4. 本地 stdin 交互命令
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <cstdlib>

#include "orcabox/common/ErrorCode.h"
#include "orcabox/common/Logger.h"
#include "orcabox/cmd/CommandShell.h"
#include "orcabox/cmd/CmdServer.h"
#include "orcabox/net/Socket.h"
#include "orcabox/capability/Capability.h"

#include "cmd_list.h"

using namespace orcabox;

// 命令函数声明（X-macro：从 ORCABOX_CMD_LIST 生成 extern 声明）
// 命令实现位于独立的 cmd/cmd_*.cpp 文件（均在 namespace orcabox 内）。
namespace orcabox {
#define ORCABOX_CMD(name, func, help, desc) extern ErrCode func(int, char**); extern void help(void);
ORCABOX_CMD_LIST
#undef ORCABOX_CMD
} // namespace orcabox

// ---------------- 日志模块表（表驱动，模拟 g_logname2type） ----------------
enum LogModId {
    MOD_APP_MAIN = 1,
    MOD_RECORD   = 2,
    MOD_NET      = 3,
    MOD_CAPA     = 4,
};

static const LogModule kLogModules[] = {
    ORCABOX_LOG_MODULE("APP_MAIN", MOD_APP_MAIN),
    ORCABOX_LOG_MODULE("RECORD",   MOD_RECORD),
    ORCABOX_LOG_MODULE("NET",      MOD_NET),
    ORCABOX_LOG_MODULE("CAPA",     MOD_CAPA),
};

// ---------------- socket 单元测试 ----------------
static void TestSocket() {
    printf("\n===== 测试 Socket 工具层 =====\n");
    if (SocketUtil::Init() != kOk) {
        printf("[FAIL] WSAStartup\n");
        return;
    }

    auto server = SocketUtil::CreateServer(19001);
    if (!server.Valid()) {
        printf("[FAIL] CreateServer\n");
        SocketUtil::Deinit();
        return;
    }

    std::thread th([&]() {
        sockaddr_in cli{};
        socklen_t len = sizeof(cli);
        SocketHandle cliFd = accept(server.Native(), (sockaddr*)&cli, &len);
        if (cliFd != kInvalidSocket) {
            char buf[64] = {0};
            Socket c(cliFd);
            int n = c.RecvAll(buf, 5, 3000);
            if (n == 5) c.SendAll(buf, 5);
        }
    });

    auto client = SocketUtil::ConnectTcp("127.0.0.1", 19001, 3000);
    if (!client.Valid()) {
        printf("[FAIL] ConnectTcp\n");
        th.join();
        SocketUtil::Deinit();
        return;
    }
    const char* msg = "hello";
    client.SendAll(msg, 5);
    char buf[6] = {0};
    int n = client.RecvAll(buf, 5, 3000);
    if (n == 5 && strncmp(buf, msg, 5) == 0) {
        printf("[PASS] TCP 回环收发: %s\n", buf);
    } else {
        printf("[FAIL] TCP 回环收发, n=%d\n", n);
    }

    th.join();
    SocketUtil::Deinit();
}

// ---------------- 交互命令（后台心跳 + stdin 输入） ----------------
static std::atomic<bool> g_running{ true };
static std::atomic<uint32_t> g_uptimeSec{ 0 };

static void RedrawPrompt() {
    printf("\r\x1b[K> ");
    std::fflush(stdout);
}

static void HeartbeatLoop() {
    while (g_running.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        if (!g_running.load()) break;
        ++g_uptimeSec;
        printf("\r\x1b[K[heartbeat] uptime=%us\n", g_uptimeSec.load());
        RedrawPrompt();
    }
}

static void InteractiveShell() {
    printf("\n========== 交互模式(后台运行) ==========\n");
    printf("程序后台运行中，每秒打印心跳。输入命令执行，'help' 查看，'quit'/'exit' 退出\n");

    std::thread heartbeat(HeartbeatLoop);
    std::string line;

    RedrawPrompt();
    while (g_running.load()) {
        if (!std::getline(std::cin, line)) break;

        if (line == "quit" || line == "exit") {
            printf("bye\n");
            break;
        }
        if (line == "help") {
            CommandShell::Instance().PrintHelpAll();
            RedrawPrompt();
            continue;
        }
        if (line.empty()) {
            RedrawPrompt();
            continue;
        }

        CommandShell::Instance().Process(line);
        RedrawPrompt();
    }

    g_running.store(false);
    if (heartbeat.joinable()) heartbeat.join();
    printf("\n交互模式退出\n");
}

// ---------------- 主入口 ----------------
int main() {
    printf("========== orcabox 抽象层测试 ==========\n");

    // ---- 1. 错误码体系 ----
    printf("\n===== 1. 错误码体系 =====\n");
    ErrCode e1 = kOk;
    ErrCode e2 = ORCABOX_ERR(ErrModule::Socket, 0x07);
    printf("  kOk=%s (%s)\n", IsOk(e1) ? "OK" : "ERR", ErrCodeStr(e1).c_str());
    printf("  socket err = %s (模块=%s 子码=0x%02X)\n",
           ErrCodeStr(e2).c_str(), ErrModuleName((ErrModule)ErrModuleOf(e2)), ErrSubOf(e2));

    // ---- 2. 日志分级框架 ----
    printf("\n===== 2. 日志分级框架 =====\n");
    Logger::Instance().RegisterModules(kLogModules, sizeof(kLogModules) / sizeof(kLogModules[0]));
    LOG_INFO(MOD_APP_MAIN, "APP_MAIN 默认级别(Note)下 info 不输出");
    LOG_NOTE(MOD_APP_MAIN, "APP_MAIN 的 note 会输出");
    LOG_ERROR(MOD_RECORD, "RECORD 错误日志，参数=%d", 42);
    LOG_INFO(MOD_NET, "NET 的 info（当前级别 Note，不显示）");
    Logger::Instance().SetLevel(MOD_NET, LogLevel::Info);
    LOG_INFO(MOD_NET, "NET 级别调为 Info 后 info 输出");

    // ---- 3. 命令注册框架（从 cmd_list.h 聚合注册） ----
    printf("\n===== 3. 命令注册框架 =====\n");
    // X-macro：从 ORCABOX_CMD_LIST 生成 CmdEntry 表项（带尾逗号）
    #define ORCABOX_CMD(name, func, help, desc) \
        CmdEntry { #name, func, desc, help },
    const CmdEntry cmdTable[] = { ORCABOX_CMD_LIST };
    #undef ORCABOX_CMD
    CommandShell::Instance().RegisterAll(cmdTable, sizeof(cmdTable) / sizeof(cmdTable[0]));

    printf("  -- 命令列表 --\n");
    CommandShell::Instance().PrintHelpAll();

    CommandShell::Instance().Process("echo hello world");
    CommandShell::Instance().Process("logset RECORD info");
    CommandShell::Instance().Process("logdump");

    // ---- 4. socket 工具层 ----
    TestSocket();

    // ---- 5. 能力集差异化 ----
    printf("\n===== 5. 能力集差异化 =====\n");
    Capability::Instance().SetDefault(DeviceCapability{});
    Capability::Instance().SetModel("AE_AC3140");
    CommandShell::Instance().Process("capa");

    Capability::Instance().SetModel("AE_AC1130");
    CommandShell::Instance().Process("capa");

    // ---- 6. 额外测试指令演示 ----
    printf("\n===== 6. 测试指令演示 =====\n");
    CommandShell::Instance().Process("status");
    CommandShell::Instance().Process("opts -n hello -c 3 -v");
    CommandShell::Instance().Process("opts -x bad");            // 演示错误参数
    CommandShell::Instance().Process("capsum AE_AC3140");
    CommandShell::Instance().Process("capsum AE_AC1130");

    printf("\n========== 全部测试结束 ==========\n");

    // 启动命令服务器（Unix socket），供其他终端注入命令。
    // socket 路径优先取环境变量 PRO_SOCK_PATH，默认 /tmp/orcabox.sock
    CmdServer cmdServer;
    const char* envSock = getenv("PRO_SOCK_PATH");
    std::string sockPath = (envSock && envSock[0]) ? std::string(envSock) : std::string("/tmp/orcabox.sock");
    if (cmdServer.Start(sockPath) == kOk) {
        printf("外部发命令: ./build/orcabox_cli <command>\n");
        printf("例如      : ./build/orcabox_cli status\n");
        printf("           ./build/orcabox_cli \"logset RECORD info\"\n");
        printf("socket    : %s\n", sockPath.c_str());
    }

    // 进入交互式命令输入模式
    InteractiveShell();

    cmdServer.Stop();

    return 0;
}