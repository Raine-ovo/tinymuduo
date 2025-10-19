#include "Socket.h"
#include "InetAddress.h"
#include "Logger.h"

#include <asm-generic/socket.h>
#include <strings.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <cstring>
#include <netinet/tcp.h>

Socket::~Socket()
{
    close(sockfd_);
}

void Socket::bindAddress(const InetAddress &localaddr)
{
    if (0 != bind(sockfd_, (sockaddr*)localaddr.getSockAddr(), sizeof(sockaddr_in)))
    {
        LOG_FATAL("bind sockfd:%d fail \n", sockfd_);
    }
}

void Socket::listen()
{
    if (0 != ::listen(sockfd_, 1024))
    {
        LOG_FATAL("listen sockfd:%d fail \n", sockfd_);
    }
}

int Socket::accept(InetAddress *peeraddr)
{
    sockaddr_in addr;
    socklen_t len = sizeof(addr);
    bzero(&addr, len);
    int connfd = ::accept4(sockfd_, (sockaddr*)&addr, &len, SOCK_CLOEXEC | SOCK_NONBLOCK);
    if (connfd >= 0)
    {
        peeraddr->setSockAddr(addr);
    }
    return connfd;
}

void Socket::shutdownWrite()
{
    if (::shutdown(sockfd_, SHUT_WR) < 0)
    {
        LOG_ERROR("sockets::shutdownWrite error");
    }
}

// 是否使用 Nagle 算法，立即发送数据而不是等待数据合并变大后再发送
void Socket::setTcpNoDelay(bool on)
{
    int optval = on ? 1 : 0;
    :: setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval));
}

// 允许重用本地地址和端口
// 允许 socket 关闭后，即使处于 TIME_WAIT 状态，其他 socket 也能立即绑定到相同的地址和端口
void Socket::setReuseAddr(bool on)
{
    int optval = on ? 1 : 0;
    :: setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
}

// 允许多个 socket 绑定到同一端口
void Socket::setReusePort(bool on)
{
    int optval = on ? 1 : 0;
    :: setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval));
}

// 启用 TCP 保活机制，检测连接是否存活
// 即 TCP 定期发送保活探针，无回应则判断连接失败并关闭 socket
void Socket::setKeepAlive(bool on)
{
    int optval = on ? 1 : 0;
    :: setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval));
}
