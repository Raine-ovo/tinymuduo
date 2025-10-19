#pragma once
#pragma GCC diagnostic ignored "-Wvariadic-macros"

// 定义日志级别 INFO ERROR FATAL DEBUG
#include <cinttypes>
#include <string>

#include "noncopyable.h"

// LOG_INFO("%s %d", arg1, arg2)
#define LOG_INFO(logmsgFormat, ...) \
    do \
    { \
        Logger &logger = Logger::instance(); \
        logger.setLogLevel(LogLevel::INFO); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__); \
        logger.log(buf); \
    } while (0);

#define LOG_ERROR(logmsgFormat, ...) \
    do \
    { \
        Logger &logger = Logger::instance(); \
        logger.setLogLevel(LogLevel::ERROR); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__); \
        logger.log(buf); \
    } while (0);

#define LOG_FATAL(logmsgFormat, ...) \
    do \
    { \
        Logger &logger = Logger::instance(); \
        logger.setLogLevel(LogLevel::FATAL); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__); \
        logger.log(buf); \
        exit(-1); \
    } while (0);

#ifdef MUDEBUG
#define LOG_DEBUG(logmsgFormat, ...) \
    do \
    { \
        Logger &logger = Logger::instance(); \
        logger.setLogLevel(LogLevel::DEBUG); \
        char buf[1024] = {0}; \
        snprintf(buf, 1024, logmsgFormat, ##__VA_ARGS__); \
        logger.log(buf); \
    } while (0);
#else
    #define LOG_DEBUG(logmsgFormat, ...)
#endif

enum class LogLevel
{
    INFO, // 普通信息
    ERROR, // 错误信息
    FATAL, // 崩溃信息
    DEBUG, // 调试信息
};

// 输出一个日志类
class Logger: noncopyable
{
public:
    // 获取日志唯一的示例对象
    static Logger& instance();
    // 设置日志级别
    void setLogLevel(LogLevel level);
    // 写日志
    void log(std::string msg);
private:
    LogLevel logLevel_;
    Logger() {}
};
