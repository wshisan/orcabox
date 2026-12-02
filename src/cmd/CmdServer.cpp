// CmdServer.cpp - 命令服务器实现
#include "orcabox/cmd/CmdServer.h"

#include <cstring>
#include <cstdio>
#include <mutex>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <io.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#endif

#include "orcabox/cmd/CommandShell.h"
#include "orcabox/net/Socket.h"

namespace orcabox {

namespace {
    // 串行化命令执行：防止外部命令输出与心跳/本地输入交错
    std::mutex g_cmdExecMutex;
}

CmdServer::~CmdServer() {
    Stop();
}

bool CmdServer::Running() const {
    return running_.load();
}

ErrCode CmdServer::Start(const std::string& socketPath) {
    if (running_.load()) return kErrAgain;   // 已启动
    if (socketPath.empty()) return kErrParam;

    socketPath_ = socketPath;
    running_.store(true);
    thread_ = std::thread(&CmdServer::ServerLoop, this);
    return kOk;
}

void CmdServer::Stop() {
    if (!running_.load()) return;
    running_.store(false);
    if (thread_.joinable()) thread_.join();
}

// 执行命令并捕获其 stdout/stderr 输出，返回捕获到的内容。
// 原理：pipe + dup2 临时重定向标准输出/错误到管道，执行后恢复并读取。
static std::string ExecuteCommandWithCapture(const std::string& cmd) {
    std::lock_guard<std::mutex> lock(g_cmdExecMutex);

#if defined(_WIN32)
    // Windows 下不做重定向捕获，直接执行（回显仍留在服务器终端）
    CommandShell::Instance().Process(cmd);
    return std::string();
#else
    int outPipe[2];
    if (pipe(outPipe) != 0) return std::string();

    int savedOut = dup(STDOUT_FILENO);
    int savedErr = dup(STDERR_FILENO);
    if (savedOut < 0 || savedErr < 0) {
        if (savedOut >= 0) close(savedOut);
        if (savedErr >= 0) close(savedErr);
        close(outPipe[0]);
        close(outPipe[1]);
        return std::string();
    }

    dup2(outPipe[1], STDOUT_FILENO);
    dup2(outPipe[1], STDERR_FILENO);
    close(outPipe[1]);

    // 执行命令
    CommandShell::Instance().Process(cmd);

    // 恢复标准输出/错误
    dup2(savedOut, STDOUT_FILENO);
    dup2(savedErr, STDERR_FILENO);
    close(savedOut);
    close(savedErr);

    // 读取捕获内容
    std::string result;
    char buf[256];
    ssize_t n;
    while ((n = read(outPipe[0], buf, sizeof(buf))) > 0) {
        result.append(buf, (size_t)n);
    }
    close(outPipe[0]);
    return result;
#endif
}

void CmdServer::ServerLoop() {
    Socket listenSock = SocketUtil::CreateUnixServer(socketPath_, 10);
    if (!listenSock.Valid()) {
        printf("[cmd_server] 创建 Unix socket 失败: %s\n", socketPath_.c_str());
        running_.store(false);
        return;
    }
    printf("[cmd_server] 监听 %s，可接收外部命令\n", socketPath_.c_str());

    // 设置监听 socket 接收超时，使阻塞的 accept 能周期醒来，
    // 以便及时响应 Stop() 退出。
    listenSock.SetRecvTimeout(200);

    while (running_.load()) {
        sockaddr_un cli{};
        socklen_t len = sizeof(cli);
        SocketHandle cliFd = accept(listenSock.Native(), (sockaddr*)&cli, &len);
        if (cliFd == kInvalidSocket) {
            if (!running_.load()) break;
            continue;
        }

        Socket cliSock(cliFd);
        // 接收一行命令（最大 4096）
        char buf[4096] = {0};
        int n = cliSock.RecvOnce(buf, sizeof(buf) - 1, 5000);
        if (n > 0) {
            // 去掉末尾换行/回车
            while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = 0;
            if (n > 0) {
                std::string cmd(buf);
                printf("\r\x1b[K[cmd_server] 收到命令: %s\n", cmd.c_str());
                // 执行并捕获结果，回写给客户端（跨进程回显）
                std::string result = ExecuteCommandWithCapture(cmd);
                if (!result.empty()) {
                    cliSock.SendAll(result.c_str(), result.size());
                }
            }
        }
        cliSock.Close();
    }

    // 清理 socket 文件
    unlink(socketPath_.c_str());
    printf("[cmd_server] 已停止\n");
}

} // namespace orcabox