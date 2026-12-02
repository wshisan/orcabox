// Socket.cpp - 套接字工具层实现
#include "orcabox/net/Socket.h"

#include <cstring>
#include <cstdio>

#if !defined(_WIN32)
#include <unistd.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/time.h>
#include <poll.h>
#include <fcntl.h>
#include <cerrno>
#endif

namespace orcabox {

namespace {
    // 平台无关的 select 等待可读
    int WaitReadable(SocketHandle fd, uint32_t waitMs) {
#if defined(_WIN32)
        fd_set rds;
        FD_ZERO(&rds);
        FD_SET(fd, &rds);
        timeval tv;
        tv.tv_sec = waitMs / 1000;
        tv.tv_usec = (waitMs % 1000) * 1000;
        return select((int)(fd + 1), &rds, nullptr, nullptr, &tv);
#else
        pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        return poll(&pfd, 1, (int)waitMs);
#endif
    }
}

// ---------------- Socket ----------------

void Socket::Close() {
    if (fd_ == kInvalidSocket) return;
#if defined(_WIN32)
    closesocket(fd_);
#else
    ::close(fd_);
#endif
    fd_ = kInvalidSocket;
}

ErrCode Socket::SendAll(const void* data, size_t len) {
    if (fd_ == kInvalidSocket || data == nullptr) return kErrPtrInvalid;
    const char* p = (const char*)data;
    size_t left = len;
    while (left > 0) {
#if defined(_WIN32)
        int n = send(fd_, p, (int)left, 0);
#else
        ssize_t n = ::send(fd_, p, left, 0);
#endif
        if (n < 0) return kErrAgain;
        left -= (size_t)n;
        p += n;
    }
    return kOk;
}

int Socket::RecvAll(void* buf, size_t len, uint32_t waitMs) {
    if (fd_ == kInvalidSocket || buf == nullptr) return -1;
    char* p = (char*)buf;
    size_t left = len;
    while (left > 0) {
        int r = WaitReadable(fd_, waitMs);
        if (r <= 0) return -1;   // 超时或出错
#if defined(_WIN32)
        int n = recv(fd_, p, (int)left, 0);
#else
        ssize_t n = ::recv(fd_, p, left, 0);
#endif
        if (n <= 0) break;       // 对端关闭
        left -= (size_t)n;
        p += n;
    }
    return (int)(len - left);
}

int Socket::RecvOnce(void* buf, size_t len, uint32_t waitMs) {
    if (fd_ == kInvalidSocket || buf == nullptr) return -1;
    int r = WaitReadable(fd_, waitMs);
    if (r <= 0) return -1;
#if defined(_WIN32)
    int n = recv(fd_, (char*)buf, (int)len, 0);
#else
    ssize_t n = ::recv(fd_, (char*)buf, len, 0);
#endif
    return (int)n;
}

ErrCode Socket::Send(const void* data, size_t len) {
    if (fd_ == kInvalidSocket || data == nullptr) return kErrPtrInvalid;
#if defined(_WIN32)
    int n = send(fd_, (const char*)data, (int)len, 0);
#else
    ssize_t n = ::send(fd_, data, len, 0);
#endif
    return n < 0 ? kErrAgain : kOk;
}

ErrCode Socket::SendBlock(const void* data, size_t len) {
    return SendAll(data, len);
}

ErrCode Socket::SetTcpNoDelay() {
    int one = 1;
#if defined(_WIN32)
    if (setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one)) != 0)
        return kErrParam;
#else
    if (setsockopt(fd_, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one)) != 0)
        return kErrParam;
#endif
    return kOk;
}

ErrCode Socket::SetRecvTimeout(uint32_t waitMs) {
#if defined(_WIN32)
    DWORD t = waitMs;
    if (setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof(t)) != 0)
        return kErrParam;
#else
    timeval tv{ (long)(waitMs / 1000), (long)((waitMs % 1000) * 1000) };
    if (setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0)
        return kErrParam;
#endif
    return kOk;
}

ErrCode Socket::SetSendTimeout(uint32_t waitMs) {
#if defined(_WIN32)
    DWORD t = waitMs;
    if (setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, (const char*)&t, sizeof(t)) != 0)
        return kErrParam;
#else
    timeval tv{ (long)(waitMs / 1000), (long)((waitMs % 1000) * 1000) };
    if (setsockopt(fd_, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) != 0)
        return kErrParam;
#endif
    return kOk;
}

ErrCode Socket::SetBlocking(bool block) {
#if defined(_WIN32)
    u_long mode = block ? 0 : 1;
    if (ioctlsocket(fd_, FIONBIO, &mode) != 0) return kErrParam;
#else
    int flags = fcntl(fd_, F_GETFL, 0);
    if (flags < 0) return kErrParam;
    if (block) flags &= ~O_NONBLOCK;
    else flags |= O_NONBLOCK;
    if (fcntl(fd_, F_SETFL, flags) != 0) return kErrParam;
#endif
    return kOk;
}

ErrCode Socket::CloseGraceful() {
#if !defined(_WIN32)
    ::shutdown(fd_, SHUT_WR);
#endif
    Close();
    return kOk;
}

// ---------------- SocketUtil ----------------

ErrCode SocketUtil::Init() {
#if defined(_WIN32)
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return kErrParam;
#endif
    return kOk;
}

void SocketUtil::Deinit() {
#if defined(_WIN32)
    WSACleanup();
#endif
}

Socket SocketUtil::Create(bool udp) {
    SocketHandle fd;
#if defined(_WIN32)
    fd = socket(AF_INET, udp ? SOCK_DGRAM : SOCK_STREAM, 0);
#else
    fd = ::socket(AF_INET, udp ? SOCK_DGRAM : SOCK_STREAM, 0);
#endif
    return Socket(fd);
}

Socket SocketUtil::CreateServer(uint16_t port, int backlog) {
    SocketHandle fd;
#if defined(_WIN32)
    fd = socket(AF_INET, SOCK_STREAM, 0);
#else
    fd = ::socket(AF_INET, SOCK_STREAM, 0);
#endif
    if (fd == kInvalidSocket) return Socket();

    int reuse = 1;
#if defined(_WIN32)
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));
#else
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

#if defined(_WIN32)
    if (bind(fd, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        listen(fd, backlog) != 0) {
        closesocket(fd);
        return Socket();
    }
#else
    if (::bind(fd, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        ::listen(fd, backlog) != 0) {
        ::close(fd);
        return Socket();
    }
#endif
    return Socket(fd);
}

Socket SocketUtil::ConnectTcp(const std::string& host, uint16_t port, uint32_t waitMs) {
    SocketHandle fd;
#if defined(_WIN32)
    fd = socket(AF_INET, SOCK_STREAM, 0);
#else
    fd = ::socket(AF_INET, SOCK_STREAM, 0);
#endif
    if (fd == kInvalidSocket) return Socket();

    std::string ip = host;
    // 域名解析
    if (StrToIpv4(host) == 0 && !host.empty()) {
        std::string resolved;
        if (DomainToIp(host, resolved) == kOk) ip = resolved;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());
    if (addr.sin_addr.s_addr == INADDR_NONE) {
        Socket tmp(fd);
        return Socket();
    }

    Socket s(fd);
    s.SetBlocking(false);
    ErrCode ret = kErrTimeout;
#if defined(_WIN32)
    if (connect(fd, (sockaddr*)&addr, sizeof(addr)) == 0 ||
        WSAGetLastError() == WSAEISCONN) {
        ret = kOk;
    } else if (WSAGetLastError() == WSAEWOULDBLOCK) {
        fd_set wfds;
        FD_ZERO(&wfds);
        FD_SET(fd, &wfds);
        timeval tv{ (long)(waitMs / 1000), (long)((waitMs % 1000) * 1000) };
        if (select((int)(fd + 1), nullptr, &wfds, nullptr, &tv) > 0) ret = kOk;
    }
#else
    if (::connect(fd, (sockaddr*)&addr, sizeof(addr)) == 0) {
        ret = kOk;
    } else if (errno == EINPROGRESS) {
        pollfd pfd{ fd, POLLOUT, 0 };
        if (poll(&pfd, 1, (int)waitMs) > 0) ret = kOk;
    }
#endif
    s.SetBlocking(true);
    if (ret != kOk) return Socket();
    return s;
}

Socket SocketUtil::ConnectUnix(const std::string& host, const std::string& clientName) {
#if defined(_WIN32)
    (void)host; (void)clientName;
    return Socket();
#else
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return Socket();
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, host.c_str(), sizeof(addr.sun_path) - 1);
    if (::connect(fd, (sockaddr*)&addr, sizeof(addr)) != 0) {
        ::close(fd);
        return Socket();
    }
    return Socket(fd);
#endif
}

ErrCode SocketUtil::ServerProcess(SocketHandle listenFd, ServerProcessFunc func, void* param) {
    if (listenFd == kInvalidSocket || !func) return kErrParam;
    while (true) {
        sockaddr_in cli{};
        socklen_t len = sizeof(cli);
        SocketHandle cliFd;
#if defined(_WIN32)
        int alen = (int)len;
        cliFd = accept(listenFd, (sockaddr*)&cli, &alen);
#else
        cliFd = ::accept(listenFd, (sockaddr*)&cli, &len);
#endif
        if (cliFd == kInvalidSocket) continue;
        func(cliFd, param);
        Socket tmp(cliFd);
    }
    return kOk;
}

uint32_t SocketUtil::StrToIpv4(const std::string& ip) {
    return inet_addr(ip.c_str());
}

std::string SocketUtil::Ipv4ToStr(const void* ipv4) {
    char buf[INET_ADDRSTRLEN] = {0};
#if defined(_WIN32)
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = *(const unsigned long*)ipv4;
    DWORD sz = sizeof(buf);
    WSAAddressToStringA((sockaddr*)&a, sizeof(a), nullptr, buf, &sz);
#else
    inet_ntop(AF_INET, ipv4, buf, sizeof(buf));
#endif
    return std::string(buf);
}

ErrCode SocketUtil::DomainToIp(const std::string& domain, std::string& outIp) {
#if defined(_WIN32)
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(domain.c_str(), nullptr, &hints, &res) != 0) return kErrNotFound;
    char buf[INET_ADDRSTRLEN] = {0};
    DWORD sz = sizeof(buf);
    WSAAddressToStringA(res->ai_addr, (DWORD)res->ai_addrlen, nullptr, buf, &sz);
    outIp = buf;
    freeaddrinfo(res);
#else
    struct addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(domain.c_str(), nullptr, &hints, &res) != 0) return kErrNotFound;
    char buf[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &((sockaddr_in*)res->ai_addr)->sin_addr, buf, sizeof(buf));
    outIp = buf;
    freeaddrinfo(res);
#endif
    return kOk;
}

ErrCode SocketUtil::ForceClose(SocketHandle fd) {
    linger ling{ 1, 0 };
#if defined(_WIN32)
    setsockopt(fd, SOL_SOCKET, SO_LINGER, (const char*)&ling, sizeof(ling));
#else
    setsockopt(fd, SOL_SOCKET, SO_LINGER, &ling, sizeof(ling));
#endif
    return kOk;
}

Socket SocketUtil::CreateUnixServer(const std::string& path, int backlog) {
#if defined(_WIN32)
    (void)path; (void)backlog;
    return Socket();
#else
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return Socket();
    ::unlink(path.c_str());
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
    if (::bind(fd, (sockaddr*)&addr, sizeof(addr)) != 0 ||
        ::listen(fd, backlog) != 0) {
        ::close(fd);
        return Socket();
    }
    return Socket(fd);
#endif
}

} // namespace orcabox