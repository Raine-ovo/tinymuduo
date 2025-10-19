#pragma once

#include "Timestamp.h"
#include "noncopyable.h"

#include <cinttypes>
#include <functional>
#include <memory>

class EventLoop;
class Timestamp;

/**
 * 理清楚 EventLoop 和 Channel 、Poller 的关系. EventLoop 相当于 Reactor 模型中的 Demultiplex
 * Channel 理解为通道，封装了 sockfd 和其感兴趣的 event，如EPOLLIN、EPOLLOUT事件
 * 还绑定了 poller 返回的具体事件
**/

class Channel: noncopyable
{
public:
    using EventCallback = std::function<void()>;
    using ReadEventCallback = std::function<void(Timestamp)>;

    Channel(EventLoop *loop, int fd);
    ~Channel();

    // fd 得到 poller 通知以后，处理事件的。
    void handleEvent(Timestamp receiveTime);

    // 设置回调函数对象
    void setReadCallback(ReadEventCallback cb) { readCallback_ = std::move(cb); }

    void setWriteCallback(EventCallback cb) { writeCallback_ = std::move(cb); }
    void setCloseCallback(EventCallback cb) { closeCallback_ = std::move(cb); }
    void setErrorCallback(EventCallback cb) { errorCallback_ = std::move(cb); }

    // 防止 channel 被手动 remove 后，channel 还在执行回调操作
    void tie(const std::shared_ptr<void>&);

    int fd() const { return fd_; }
    int events() const { return events_; }
    // 监听是 poller 监听而不是 channel ，因此要有设置 revents 的接口
    void set_revents(int revt) { revents_ = revt; }

    // 设置 fd 相应的事件状态，update 调用 epoll ctl 把这个添加到事件中
    void enableReading() { events_ |= kReadEvent; update(); }
    void disableReading() { events_ &= ~kReadEvent; update(); }
    void enableWriting() { events_ |= kWriteEvent; update(); }
    void disableWriting() { events_ &= ~kWriteEvent; update(); }
    void disableAll() { events_ = kNoneEvent; update(); }

    // 返回 fd 当前的事件状态
    bool isNoneEvent() const { return events_ == kNoneEvent; }
    bool isWriting() const { return events_ & kWriteEvent; }
    bool isReading() const { return events_ & kReadEvent; }

    int index() { return index_; }
    void set_index(int idx) { index_ = idx; }

    EventLoop* ownerLoop() const { return loop_; }
    void remove();

private:

    void update();
    void handleEventWithGuard(Timestamp receiveTime);

    static const int kNoneEvent;
    static const int kReadEvent;
    static const int kWriteEvent;

    EventLoop *loop_; // 事件循环
    const int fd_; // fd，poller 监听的对象
    int events_; // 注册 fd 感兴趣的事件
    int revents_; // poller 返回的具体发生的事件
    int index_;

    std::weak_ptr<void> tie_;
    bool tied_;

    // channel 通道中能够获知 fd 最终发生的具体的事件 revents，所以它负责调用具体事件的回调操作
    ReadEventCallback readCallback_;
    EventCallback writeCallback_;
    EventCallback closeCallback_;
    EventCallback errorCallback_;
};
