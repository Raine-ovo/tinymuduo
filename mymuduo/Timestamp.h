#pragma once

#include <cstdint>
#include <iostream>

class Timestamp
{
public:
    Timestamp();
    // 防止进行 Timestamp 对象 和 int64_t 的隐式转换
    explicit Timestamp(int64_t microSecondsSinceEpoch);
    static Timestamp now();
    std::string toString() const;

private:
    int64_t microSecondsSinceEpoch_;
};