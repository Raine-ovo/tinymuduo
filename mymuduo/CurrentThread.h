#pragma once

namespace CurrentThread {

    /*
      __thread 的作用：声明线程局部存储变量，让变量在每个线程中拥有独立的副本
      如果不加 __thread 关键字，则全局共享同一个变量示例

      这个 namespace 的作用是获取线程的线程 id
      pthread_self() 也能获取线程 id ，但是其返回的是 pthread 库层面的线程 id，仅在这个进程内唯一
      其线程 id 和系统内的线程 id 不同，系统调用的 gettid() 获取的是内核级线程 id ，其在系统全局唯一
    */

    extern __thread int t_cached_tid;

    void cacheTid();

    inline int tid()
    {
        if (__builtin_expect(t_cached_tid == 0, 0))
        {
            // 如果是 0 ，就是还没获取 tid
            cacheTid();
        }
        return t_cached_tid;
    }

}
