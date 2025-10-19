// 基于 moduo 实现的服务器

/*
Moduo 网络库给用户提供了两个主要的类
TcpServer：用于编写服务器程序
TcpClient：用于编写客户端程序

epoll + 线程池 网络服务器模型
好处：能够把网络 I/O 的代码和业务代码区分开
业务代码只需要关注用户的连接和断开，用户的可读写事件
*/

#include <muduo/base/Timestamp.h>
#include <muduo/net/Buffer.h>
#include <muduo/net/Callbacks.h>
#include <muduo/net/InetAddress.h>
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <iostream>
#include <functional>
#include <string>

// 基于 muduo 网络库开发服务器程序
// 1. 组合 TcpServer 对象
// 2. 创建 EventLoop 事件循环对象指针
// 3. 明确 TcpServer 构造函数需要什么参数，输出 ChatServer 的构造函数
// 4. 在当前服务器类的构造函数中，注册处理连接的回调函数和处理读写事件的回调函数
// 5. 设置合适的服务端线程数量，muduo 库会自己分配 I/O 线程 和 Worker 线程
class ChatServer
{
public:
    ChatServer(muduo::net::EventLoop* loop, // 事件循环
            const muduo::net::InetAddress& listenAddr, // 监听地址 ip + port
            const std::string& nameArg) // 服务器名称
            :_server(loop, listenAddr, nameArg), _loop(loop)
    {
        // 给服务器注册用户连接的创建和断开回调
        // 告诉 loop：如果有客户端连接/断开，就调用 onConnection 函数
        // 使用 place holder 作为 onConnction 参数占位符
        _server.setConnectionCallback(
            std::bind(&ChatServer::onConnection, this, std::placeholders::_1)
        );

        // 给服务器注册用户读写事件回调
        _server.setMessageCallback(
            std::bind(&ChatServer::onMessage, this, 
                std::placeholders::_1, std::placeholders::_2, std::placeholders::_3)
        );
        
        // 设置服务器端的线程数量   1个 I/O 线程，3 个业务处理线程（即 onMessage）
        _server.setThreadNum(4);
    }

    // 开启事件循环
    void start() {
        _server.start();
    }

private:
    // 专门处理用户的连接创建和断开 epoll
    void onConnection(const muduo::net::TcpConnectionPtr &conn)
    {
        // 连接成功了，打印连接信息
        if (conn->connected()) 
        {
            std::cout << conn->peerAddress().toIpPort() << " -> " <<
            conn->localAddress().toIpPort() << " state: online" << std::endl;
        } 
        else 
        {
            std::cout << conn->peerAddress().toIpPort() << " -> " <<
            conn->localAddress().toIpPort() << " state: offline" << std::endl;

            conn->shutdown(); // close(fd) 把服务端的 fd 资源关闭
            // _loop->quit(); // 退出 epoll ，服务结束
        }
    }

    // 专门处理用户的读写事件
    void onMessage(const muduo::net::TcpConnectionPtr& conn, // Tcp 连接
        muduo::net::Buffer *buffer, // 缓冲区
        muduo::Timestamp time) // 接收到数据的时间信息
    {
        // 把接受的数据放到 buf 中
        std::string buf = buffer->retrieveAllAsString();
        std::cout << "recv data: " << buf << " time: " << time.toString() << std::endl;
        // 把接收到的数据返回客户端
        conn->send(buf);
    }
    muduo::net::TcpServer _server; // # 1
    muduo::net::EventLoop *_loop; // # 2
};

int main()
{
    muduo::net::EventLoop loop; // epoll
    muduo::net::InetAddress addr("127.0.0.1", 6000); // 定义 server 的 ip 和 端口
    ChatServer server(&loop, addr, "ChatServer");
    
    server.start(); // 启动 server，listenfd epoll_ctl=>epoll
    loop.loop(); // epoll_wait 以阻塞方式等待新用户，已连接用户的读写操作等
    /*
        注意这里 loop 相当于事件调度器，它本身只负责等待事件和发送事件，相当于 Reactor 模型的 主 Reactor
        muduo 库中负责 I/O 事件的线程是 非阻塞 + epoll，而这个 epoll 就是由 loop 实现的
    */

    return 0;
}