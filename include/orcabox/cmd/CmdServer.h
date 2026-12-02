// CmdServer.h - 命令服务器（Unix domain socket）
//
// 借鉴原工程 cmd_server_task + cmd_client 的跨进程命令注入机制：
// 服务端在后台线程监听 Unix 域套接字，接收客户端发送的命令字符串，
// 交给 CommandShell 执行。这样可以在另一个终端/进程向运行中的程序发命令。
#pragma once

#include <string>
#include <thread>
#include <atomic>

#include "orcabox/common/ErrorCode.h"

namespace orcabox {

// 命令服务器（后台线程监听 Unix socket）
class CmdServer {
public:
    CmdServer() = default;
    ~CmdServer();

    CmdServer(const CmdServer&) = delete;
    CmdServer& operator=(const CmdServer&) = delete;

    // 启动服务器，监听指定 Unix socket 路径。
    // 返回 kOk 启动成功；重复启动返回 kErrAgain。
    ErrCode Start(const std::string& socketPath);

    // 停止服务器并回收线程
    void Stop();

    // 是否运行中
    bool Running() const;

private:
    void ServerLoop();

    std::string socketPath_;
    std::thread thread_;
    std::atomic<bool> running_{ false };
};

} // namespace orcabox