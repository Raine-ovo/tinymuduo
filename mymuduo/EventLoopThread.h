#pragma once

#include "noncopyable.h"
#include "Thread.h"

#include <condition_variable>
#include <functional>
#include <mutex>

class EventLoop;

// 实现 one loop one thread 的类，主要整合 loop 和 对应 thread
class EventLoopThread: noncopyable
{
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;

    EventLoopThread(const ThreadInitCallback &cb = ThreadInitCallback(),
        const std::string &name = std::string());
    ~EventLoopThread();

    EventLoop* startLoop();

private:
    void threadFunc();

    EventLoop *loop_;
    bool exiting_; // 停止
    Thread thread_;
    std::mutex mutex_;
    // 用于实现线程之间的条件等待与通知机制，配合互斥锁使用
    // 它允许一个或多个线程阻塞等待某个条件的成立，而其他线程在条件满足时通知这些等待的线程继续执行
    std::condition_variable cond_;
    ThreadInitCallback callback_;
};
