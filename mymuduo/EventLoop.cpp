#include "EventLoop.h"
#include "Logger.h"
#include "Poller.h"
#include "Channel.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <sys/eventfd.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

// 防止一个线程创建多个 EventLoop   thread_local
__thread EventLoop *t_loopInThisThread = nullptr;

// 定义默认的 Poller IO 复用接口的超时时间
const int kPollTimeMs = 10000;

// 创建 wakeupfd ，用来 notify 唤醒 subReactor 处理新的 channel
int createEventfd()
{
    int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (evtfd < 0)
    {
        LOG_FATAL("func=%s => eventfd error: %d", __FUNCTION__, errno);
    }
    return evtfd;
}

EventLoop::EventLoop()
    : looping_(false)
    , quit_(false)
    , callingPendingFunctors_(false)
    , threadId_(CurrentThread::tid())
    , poller_(Poller::newDefaultPoller(this))
    , wakeupFd_(createEventfd())
    , wakeupChannel_(new Channel(this, wakeupFd_))
{
    LOG_DEBUG("EventLoop created %p in thread %d \n", this, threadId_)
    if (t_loopInThisThread)
    {
        LOG_FATAL("Another EventLoop %p exists in this thread %d \n", t_loopInThisThread, threadId_);
    }
    else
    {
        t_loopInThisThread = this;
    }

    // 设置 wakeupFd 的事件类型以及发生事件后的回调操作
    wakeupChannel_->setReadCallback(std::bind(&EventLoop::handleRead, this));
    // 每一个 eventloop 都将监听 wakeup channel 的 epollin 读事件了
    wakeupChannel_->enableReading();
}

EventLoop::~EventLoop()
{
    wakeupChannel_->disableAll();
    wakeupChannel_->remove();
    ::close(wakeupFd_);
    t_loopInThisThread = nullptr;
}

void EventLoop::loop()
{
    looping_ = true;
    quit_ = false;

    LOG_INFO("EventLoop %p start looping \n", this);

    while(!quit_)
    {
        activeChannels_.clear();
        // 监听两类 fd   一种是 client 的 fd ，一种是 wakeup fd
        pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
        for (Channel *channel : activeChannels_)
        {
            // poller 监听哪些 channel 发生事件了，然后上报给 eventloop，通知 channel 处理相应事件
            channel->handleEvent(pollReturnTime_);
        }
        // 执行当前 EventLoop 事件循环需要处理的回调操作
        /*
         IO 线程 (main loop) 主要做 accept 新用户连接，返回 fd ，用 channel 打包
         这个 channel 需要给 sub loop 来处理

         mainloop 事先注册一个回调 cb（需要 subloop 来执行）
         wakeup subloop 后，执行下面的方法，执行之前 mainloop 注册的回调函数
        */
        doPendingFunctors();
    }

    LOG_INFO("EventLoop %p stop looping. \n", this);
    looping_ = false;
}

// 退出事件循环
// 1. loop 在自己的线程中调用 quit
// 2. 在非 loop 的线程中，调用 loop 的 quit
void EventLoop::quit()
{
    quit_ = true;

    if (!isInLoopThread()) // 如果是其他线程调用 quit ，比如在一个 subloop 中调用 mainloop 的 quit
    {
        // 确保强制唤醒事件循环线程，立即退出
        wakeup();
    }
}

// 在当前 loop 中执行 cb
void EventLoop::runInLoop(Functor cb)
{
    if (isInLoopThread()) // 在当前的 loop 线程中执行 cb
    {
        cb();
    }
    else // 在非 loop 线程中执行 cb
    /*
     在多线程编程时，其他线程可能会调用别的 event loop 的方法，所以需要判断当前调用方法的
     线程是否是 event loop 的所属线程，这是为了保证线程安全和避免竟态条件
    */
    {
        queueInLoop(cb); // 放到队列中
    }
}

void EventLoop::queueInLoop(Functor cb)
{
    {
        std::unique_lock<std::mutex> lock(mutex_);
        pendingFunctors_.emplace_back(cb);
    }

    // 唤醒相应的，需要执行上面回调操作的 loop 的线程了
    if (!isInLoopThread() || callingPendingFunctors_)
    {
        /*
         1. 非自己所属线程，则说明是由其他线程发来的回调函数，需要由自己执行，需要唤醒
         2. 当前正在执行回调函数，但是 loop 又有了新的回调 则需要唤醒来继续执行新的回调函数，否则下次 loop 循环会阻塞在 epoll_wait
        */
        wakeup(); // 唤醒 loop 所在线程
    }
}

/*
 通过读取 wakeupFd_ 的数据来消费唤醒信号，保证事件循环能从阻塞状态中唤醒并处理新事件

 因为 epoll 是采用的阻塞模式，通常会被阻塞在 epoll_wait 这样的系统调用，等待 IO 事件
 阻塞时线程会处于休眠状态
 当其他线程（主 Reactor）需要让事件循环线程立即执行某个操作，就需要唤醒，将这个线程从阻塞中返回，恢复运行

 wakeupFd_ 是一个特殊的文件描述符，专门用于唤醒
*/
void EventLoop::handleRead()
{
    uint64_t one = 1;
    ssize_t n = read(wakeupFd_, &one, sizeof one);
    if (n != sizeof(one))
    {
        LOG_ERROR("EventLoop::handelRead() reads %lu bytes instead of 8 \n", n);
    }
}

// 用来唤醒 loop 所在的线程 向 wakeupfd_ 写一个数据，wakeupChannel 就发生读事件，当前 loop 线程被唤醒
void EventLoop::wakeup()
{
    uint64_t one = 1;
    ssize_t n = write(wakeupFd_, &one, sizeof(one));
    if (n != sizeof(one))
    {
        LOG_ERROR("EventLoop::wakeup() reads %lu bytes instead of 8", n);
    }
}

void EventLoop::updateChannel(Channel *channel)
{
    poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel *channel)
{
    poller_->removeChannel(channel);
}

bool EventLoop::hasChannel(Channel *channel)
{
    return poller_->hasChannel(channel);
}

void EventLoop::doPendingFunctors() // 执行回调
{
    std::vector<Functor> functors;

    // 当前是否在回调
    callingPendingFunctors_ = true;

    {
        std::unique_lock<std::mutex> lock(mutex_);
        /*
         为什么用 swap 而不是直接访问 pendingFunctors ?
         pendingFunctors 是被互斥锁保护的共享队列，如果直接在锁内遍历并回调，会导致锁的持有时间过长，
         回调执行可能很慢，其他线程调用 queueInLoop 时会因为等待锁而阻塞，降低并发效率。
         通过 swap 将队列内容转移到局部变量 functors 后，就可以立即释放锁，让其他线程能继续投递回调，减少阻塞。
        */
        functors.swap(pendingFunctors_);
    }

    for (const Functor &functor : functors)
    {
        functor(); // 执行当前 loop 需要执行的回调操作
    }

    callingPendingFunctors_ = false;
}
