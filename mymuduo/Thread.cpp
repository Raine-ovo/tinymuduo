#include "Thread.h"
#include "CurrentThread.h"

#include <cstdio>
#include <memory>
#include <thread>
#include <semaphore.h>

std::atomic_int Thread::numCreated_(0);

Thread::Thread(ThreadFunc func, const std::string &name)
    : started_(false)
    , joined_(false)
    , tid_(0)
    , func_(std::move(func))
    , name_(name)
{
    setDefaultName();
}

void Thread::setDefaultName()
{
    int num = ++ numCreated_;
    if (name_.empty())
    {
        char buf[32] = {0};
        snprintf(buf, sizeof(buf), "Thread%d", num);
        name_ = buf;
    }
}

Thread::~Thread()
{
    if (started_ && !joined_)
    {
        thread_->detach(); // thread 类提供的设置分离线程的方法
    }
}

void Thread::start() // 一个 Thread 对象，记录的就是一个线程的详细信息
{
    started_ = true;
    sem_t sem;
    sem_init(&sem, false, 0);
    // 开启线程
    thread_ = std::make_shared<std::thread>(std::thread([&]() {
        // 获取线程 tid 值
        tid_ = CurrentThread::tid(),
        sem_post(&sem); // 信号量 + 1
        func_(); // 开启一个新线程，专门执行该线程函数
    }));

    // 等待获取上面新创建的线程的 tid 值，因为这个 tid 可能是 0
    sem_wait(&sem);
}

void Thread::join()
{
    joined_ = true;
    // 阻塞当前线程，等待目标线程执行完毕后再继续执行
    thread_->join();
}
