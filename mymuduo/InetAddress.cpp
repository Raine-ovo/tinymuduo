#include "InetAddress.h"
#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <strings.h>
#include <sys/socket.h>
#include <string.h>

InetAddress::InetAddress(uint16_t port, std::string ip)
{
    // 清零地址结构，避免内存垃圾
    bzero(&addr_, sizeof(addr_));
    addr_.sin_family = AF_INET; // 设置地址族为 IPv4
    addr_.sin_port = htons(port); // 端口号转化为网络字节序（大端字节序）并复制
    addr_.sin_addr.s_addr = inet_addr(ip.c_str()); // ip 地址字符串转化为网络字节序
}

std::string InetAddress::toIp() const
{
    // addr_
    char buf[64] = {0};
    ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    return buf;
}

std::string InetAddress::toIpPort() const
{
    // ip: port
    char buf[64] = {0};
    ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    size_t end = strlen(buf);
    uint16_t port = ntohs(addr_.sin_port);
    snprintf(buf + end, sizeof(buf) - end, ":%u", port);
    return buf;
}

uint16_t InetAddress::toPort() const
{
    return ntohs(addr_.sin_port);
}

#include <iostream>
int main ()
{
    InetAddress addr(8080);
    std::cout << addr.toIpPort() << std::endl;
}