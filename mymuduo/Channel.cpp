#include "Channel.h"
#include "EventLoop.h"
#include "Timestamp.h"
#include "Logger.h"

#include <memory>
#include <sys/epoll.h>

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI;
const int Channel::kWriteEvent = EPOLLOUT;

Channel::Channel(EventLoop *loop, int fd)
    : loop_(loop), fd_(fd), events_(0), revents_(0), index_(-1), tied_(false)
{
}

Channel::~Channel()
{

}

// channel 的 tie 方法什么时候调用过
// 一个 TcpConnection 新连接创建的时候 TcpConnection => Channel
void Channel::tie(const std::shared_ptr<void> &obj)
{
    tie_ = obj;
    tied_ = true;
}

/*
    当改变 channel 所表示 fd 的 event 事件后，需要 update 负责在 poller 中更改 fd 相应的事件
    EventLoop => ChannelList  Poller
*/
void Channel::update()
{
    // 通过 channel 所属的 EventLoop 调用 poller 的相应方法，注册 fd 的 event 事件
    // TODO: add code...
    loop_->updateChannel(this);

}

// 在 channel 所属的 eventloop 中，把当前的 channel 删除
void Channel::remove()
{
    // TODO: add code...
    loop_->removeChannel(this);

}

void Channel::handleEvent(Timestamp receiveTime)
{
    // tied 标志是否启用了生命周期保护
    if (tied_)
    {
        // 尝试把弱指针提升到强指针，如果成功则说明对象还存在，可以安全处理事件
        std::shared_ptr<void> guard = tie_.lock();
        if (guard)
        {
            handleEventWithGuard(receiveTime);
        }
    }
    else
    {
        handleEventWithGuard(receiveTime);
    }
}

// 根据 poller 通知的 channel 发生的具体事件，由 channel 负责调用具体的操作
/*
 EPOLLHUB: 连接挂起 Hang Up
 EPOLLERR: 错误事件
 EPOLLIN:  可读事件
 EPOLLPRI: 紧急数据可读
 EPOLLOUT: 可写事件
*/
void Channel::handleEventWithGuard(Timestamp receiveTime)
{
    LOG_INFO("channel handle revents: %d", revents_);

    // 如果事件是连接挂起并且没有可读事件
    // 意味着连接被关闭且没有新数据可以读取，则应该关闭事件并启用连接关闭回调函数
    if ((revents_ & EPOLLHUP) && !(revents_ & EPOLLIN))
    {
        if (closeCallback_)
        {
            closeCallback_();
        }
    }

    if (revents_ & EPOLLERR)
    {
        if (errorCallback_)
        {
            errorCallback_();
        }
    }

    if (revents_ & (EPOLLIN | EPOLLPRI))
    {
        if (readCallback_)
        {
            readCallback_(receiveTime);
        }
    }

    if (revents_ & EPOLLOUT)
    {
        if (writeCallback_)
        {
            writeCallback_();
        }
    }
}
