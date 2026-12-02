// Socket.h - 套接字工具层
//
// 借鉴原工程 sys_socket_* 的封装思想，提供跨平台的
// TCP/UDP 创建、完整收发(带超时)、服务器框架、地址转换等接口。
// Windows (winsock2) 与 POSIX 双平台。
#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <functional>

#include "orcabox/common/ErrorCode.h"

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using SocketHandle = SOCKET;
    constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    using SocketHandle = int;
    constexpr SocketHandle kInvalidSocket = -1;
#endif

namespace orcabox {

// 套接字服务端回调：返回接收到的字节处理结果
using ServerProcessFunc = std::function<int(SocketHandle cliFd, void* param)>;

// RAII 套接字封装
class Socket {
public:
    Socket() = default;
    Socket(SocketHandle fd) : fd_(fd) {}

    ~Socket() { Close(); }

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept : fd_(other.fd_) { other.fd_ = kInvalidSocket; }
    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) { Close(); fd_ = other.fd_; other.fd_ = kInvalidSocket; }
        return *this;
    }

    SocketHandle Native() const { return fd_; }
    bool Valid() const { return fd_ != kInvalidSocket; }

    // 关闭并重置句柄
    void Close();

    // 完整发送（直到发完）
    ErrCode SendAll(const void* data, size_t len);

    // 完整接收（直到读满或超时）。返回实际读到的字节数。
    int RecvAll(void* buf, size_t len, uint32_t waitMs = 3000);

    // 尝试接收一次（不定长）
    int RecvOnce(void* buf, size_t len, uint32_t waitMs = 3000);

    // 发送数据（一次 send）
    ErrCode Send(const void* data, size_t len);

    // 阻塞发送
    ErrCode SendBlock(const void* data, size_t len);

    // 设置 TCP_NODELAY
    ErrCode SetTcpNoDelay();

    // 设置接收超时
    ErrCode SetRecvTimeout(uint32_t waitMs);

    // 设置发送超时
    ErrCode SetSendTimeout(uint32_t waitMs);

    // 阻塞/非阻塞设置：0 阻塞，1 非阻塞
    ErrCode SetBlocking(bool block);

    // 优雅关闭（发送完缓冲区）
    ErrCode CloseGraceful();

private:
    SocketHandle fd_ = kInvalidSocket;
};

// Socket 工具类（静态接口）
class SocketUtil {
public:
    // 初始化（Windows 需 WSAStartup）
    static ErrCode Init();

    // 清理（Windows 需 WSACleanup）
    static void Deinit();

    // 创建 TCP/UDP 套接字
    static Socket Create(bool udp);

    // 创建服务器并监听（返回监听套接字，已 bind+listen）
    static Socket CreateServer(uint16_t port, int backlog = 10);

    // 创建 TCP 客户端并连接（带超时）
    static Socket ConnectTcp(const std::string& host, uint16_t port, uint32_t waitMs = 15000);

    // 创建 Unix 域客户端（仅 POSIX 有效）
    static Socket ConnectUnix(const std::string& host, const std::string& clientName = "");

    // 服务器框架：accept + 回调处理，回调内不需要关闭套接字
    static ErrCode ServerProcess(SocketHandle listenFd, ServerProcessFunc func, void* param);

    // 地址转换
    static uint32_t StrToIpv4(const std::string& ip);
    static std::string Ipv4ToStr(const void* ipv4);

    // 主机名/域名 -> IP
    static ErrCode DomainToIp(const std::string& domain, std::string& outIp);

    // 设置 socket 关闭后清空缓冲（强制关闭）
    static ErrCode ForceClose(SocketHandle fd);

    // 创建 Unix 域服务器（仅 POSIX）
    static Socket CreateUnixServer(const std::string& path, int backlog = 10);
};

} // namespace orcabox