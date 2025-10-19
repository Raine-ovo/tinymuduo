#include "EPollPoller.h"
#include "Channel.h"
#include "EventLoop.h"
#include "Poller.h"
#include "Logger.h"
#include "Timestamp.h"

#include <sys/epoll.h>
#include <cstring>
#include <cerrno>
#include <unistd.h>

// new 表示 channel 未加入的 poller 中
const int kNew = -1; // channel 的成员 index_ = -1
// channel 已经添加到 poller
const int kAdded = 1;
// channel 从 poller 中删除
const int kDeleted = 2;

EPollPoller::EPollPoller(EventLoop *loop)
    : Poller(loop)
    , epollfd_(::epoll_create1(EPOLL_CLOEXEC))
    , events_(kInitEventListSize) // std::vector<epoll_event>
{
    if (epollfd_ < 0)
    {
        LOG_FATAL("epoll_create error:%d, \n", errno);
    }
}

Timestamp EPollPoller::poll(int timeoutMs, ChannelList *activeChannels)
{
    // 执行频繁，因此使用 debug 模式更合理，否则影响 poll 效率
    LOG_INFO("func=%s => fd total count:%d\n", __FUNCTION__, static_cast<int>(channels_.size()));

    // 发生事件的数量
    // 开启轮询事件，发生事件包括其对应的其他信息会直接写入 events_ 中
    int numEvents = ::epoll_wait(epollfd_, &*events_.begin(), static_cast<int>(events_.size()), timeoutMs);
    int saveErrno = errno;
    Timestamp now(Timestamp::now());

    if (numEvents > 0)
    {
        LOG_INFO("%d events happened \n", numEvents);
        fillActiveChannels(numEvents, activeChannels);
        if (numEvents == events_.size())
        {
            // 对 vector 扩容
            events_.resize(events_.size() * 2);
        }
    }
    else if (numEvents == 0)
    {
        // nothing
        LOG_DEBUG("%s timeout! \n", __FUNCTION__);
    }
    else
    {
        if (saveErrno != EINTR)
        {
            // loop 是并发的，所以可能在这里 errno 被其他 loop 赋值，需要拿到最开始的 errno
            errno = saveErrno;
            LOG_ERROR("EPollPoller::poll() err!");
        }
    }

    return now;
}

EPollPoller::~EPollPoller()
{
    // 关闭 epoll 文件描述符
    ::close(epollfd_);
}

// channel update remove => EventLoop updateChannel removeChannel => Poller update remove
/**
 *              EventLoop => poller.poll
 *    ChannelList       Poller
 *                     ChannelMap <fd, channel*>
**/
void EPollPoller::updateChannel(Channel *channel)
{
    // index 指的的 epollpoller 的三种状态
    const int index = channel->index();
    LOG_INFO("func=%s => fd=%d event=%d index=%d \n", __FUNCTION__, channel->fd(), channel->events(), index);

    if (index == kNew || index == kDeleted)
    {
        if (index == kNew)
        {
            int fd = channel->fd();
            channels_[fd] = channel;
        }
        channel->set_index(kAdded);
        update(EPOLL_CTL_ADD, channel);
    }
    else // channel 已经在 poller 上注册过了
    {
        int fd = channel->fd();
        if (channel->isNoneEvent())
        {
            channel->set_index(kDeleted);
            update(EPOLL_CTL_DEL, channel);
        }
        else
        {
            update(EPOLL_CTL_MOD, channel);
        }
    }
}

// 从 poller 中删除 channel
void EPollPoller::removeChannel(Channel *channel)
{
    int fd = channel->fd();
    channels_.erase(fd);

    int index = channel->index();

    LOG_INFO("func=%s => fd=%d event=%d index=%d \n", __FUNCTION__, channel->fd(), channel->events(), index);

    if (index == kAdded)
    {
        update(EPOLL_CTL_DEL, channel);
    }
    channel->set_index(kNew);
}

// 填写活跃的连接
void EPollPoller::fillActiveChannels(int numEvents, ChannelList *activeChannels) const
{
    for (int i = 0; i < numEvents; ++ i)
    {
        Channel *channel = static_cast<Channel*>(events_[i].data.ptr);
        channel->set_revents(events_[i].events);
        activeChannels->push_back(channel); //EventLoop 拿到了它的 poller 给它返回的所有发生事件的 channel 列表了
    }
}

void EPollPoller::update(int operation, Channel *channel)
{
    epoll_event event;
    memset(&event, 0, sizeof(event));

    int fd = channel->fd();

    event.data.fd = fd;
    event.events = channel->events();
    event.data.ptr = channel;

    if (::epoll_ctl(epollfd_, operation, fd, &event) < 0)
    {
        if (operation == EPOLL_CTL_DEL)
        {
            LOG_ERROR("epoll_ctl del error: %d \n", errno);
        }
        else
        {
            LOG_FATAL("epoll_ctl add/modify error:%d \n", errno);
        }
    }
}
