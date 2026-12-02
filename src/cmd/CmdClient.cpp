// CmdClient.cpp - 命令客户端（独立可执行）
//
// 两种模式:
//  1) 单发模式: orcabox_cli <command...>           发送一条命令后退出
//               orcabox_cli -s <path> <command...>
//  2) 交互模式: orcabox_cli（无参数）              进入交互 shell，直接敲命令发送
//  帮助:        orcabox_cli -h / --help
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cstdlib>
#include <iostream>

#include "orcabox/common/ErrorCode.h"
#include "orcabox/net/Socket.h"

using namespace orcabox;

// 默认命令服务器 socket 路径：优先取环境变量 PRO_SOCK_PATH，否则用默认值
static const char* kDefaultSocketPath = "/tmp/orcabox.sock";

static std::string GetDefaultSocketPath() {
    const char* env = getenv("PRO_SOCK_PATH");
    if (env && env[0]) return std::string(env);
    return std::string(kDefaultSocketPath);
}

// 向服务器发送一条命令，并读取服务器回显的结果打印出来。
static bool SendCommand(const std::string& sockPath, const std::string& cmd) {
    Socket cli = SocketUtil::ConnectUnix(sockPath);
    if (!cli.Valid()) {
        printf("连接命令服务器 %s 失败(服务器未运行?)\n", sockPath.c_str());
        return false;
    }
    cli.SendAll(cmd.c_str(), cmd.size());

    // 读取服务器回显（命令执行结果）
    char buf[8192] = {0};
    int n = cli.RecvOnce(buf, sizeof(buf) - 1, 3000);
    if (n > 0) {
        printf("%s", buf);
        if (buf[n-1] != '\n') printf("\n");
    }
    cli.Close();
    return true;
}

static void PrintUsage() {
    printf("用法:\n");
    printf("  单发: orcabox_cli <command...>          (默认 socket %s)\n", kDefaultSocketPath);
    printf("        orcabox_cli -s <path> <command...>\n");
    printf("  交互: orcabox_cli                       (进入交互 shell)\n");
    printf("        orcabox_cli -s <path>\n");
    printf("例:   orcabox_cli status\n");
    printf("      orcabox_cli \"logset RECORD info\"\n");
}

int main(int argc, char** argv) {
    std::string sockPath = GetDefaultSocketPath();

    // 帮助
    if (argc == 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        PrintUsage();
        return 0;
    }

    // 解析 "-s <path>"
    int firstArg = 1;
    if (argc >= 3 && strcmp(argv[1], "-s") == 0) {
        sockPath = argv[2];
        firstArg = 3;
    }

    if (SocketUtil::Init() != kOk) return 1;

    // ---- 有命令参数：单发模式 ----
    if (argc > firstArg) {
        std::string cmd;
        for (int i = firstArg; i < argc; ++i) {
            if (i > firstArg) cmd += ' ';
            cmd += argv[i];
        }
        SendCommand(sockPath, cmd);
        SocketUtil::Deinit();
        return 0;
    }

    // ---- 无命令参数：交互模式 ----
    printf("========== 命令客户端 (交互模式) ==========\n");
    printf("socket: %s\n", sockPath.c_str());
    printf("直接输入命令发送，输入 quit/exit 退出\n");

    std::string line;
    while (true) {
        printf("cmd> ");
        std::fflush(stdout);
        if (!std::getline(std::cin, line)) break;   // EOF
        if (line.empty()) continue;
        if (line == "quit" || line == "exit") {
            printf("bye\n");
            break;
        }
        SendCommand(sockPath, line);
    }

    SocketUtil::Deinit();
    return 0;
}