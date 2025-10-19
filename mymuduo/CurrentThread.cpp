#include "CurrentThread.h"

#include <unistd.h>
#include <sys/syscall.h>

namespace CurrentThread
{
    __thread int t_cached_tid = 0;

    void cacheTid()
    {
        if (t_cached_tid == 0)
        {
            // 通过 linux 系统调用，获取当前线程的 tid 值
            t_cached_tid = static_cast<pid_t>(::syscall(SYS_gettid));
        }
    }
}
