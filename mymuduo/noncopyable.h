#pragma once

/*
    noncopyable 被继承后，派生类对象可以正常构造和析构，但是派生类对象
    无法进行拷贝构造和赋值操作
*/

class noncopyable
{
public:
    // 删除拷贝构造
    noncopyable(const noncopyable&) = delete;
    // 删除赋值运算符
    noncopyable& operator=(const noncopyable) = delete;
protected:
    /*
        构造函数设为 protected ，防止直接实例化 noncopyable ，因为它是一个工具类，无需单独使用
        但允许派生类调用，因为派生类构造时会先调用基类构造函数

        析构函数设为 protected ，确保了 noncopyable 只能作为基类使用
    */
    noncopyable() = default;
    ~noncopyable() = default;
};