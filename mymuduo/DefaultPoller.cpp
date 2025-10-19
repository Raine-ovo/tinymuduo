#include "EPollPoller.h"
#include "Poller.h"

#include <cstdlib>

/*
 把 newDefaultPoller 放到 defaultPoller 中而不是 Poller 中
 这是一种接口与实现分离的设计模式，目的是解耦抽象接口和具体实现
 即不应该把接口的派生类应用的接口的实现中，其实现细节不应侵入抽象接口的代码文件，即 Poller.cpp
*/

Poller* Poller::newDefaultPoller(EventLoop *loop)
{
    if (::getenv("MUDUO_USE_POLL")) {
        return nullptr; // 生成 poll 的实例
    }
    else
    {
        return new EPollPoller(loop); // 生成 epoll 的实例
    }
}
