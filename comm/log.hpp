#pragma once

/*
打印日志
*/

#include <iostream>
#include <string>
#include "util.hpp"

namespace ns_log
{
    // 引入工具类
    using namespace ns_util;

    // 日志等级
    enum
    {
        INFO, // 是整数
        DEBUG,
        WARNING,
        ERROR,
        FATAL
    };

    // 返回一个标准输出流
    inline std::ostream &log(const std::string &level, const std::string &file_name, int line)
    {
        // 添加日志等级
        std::string message = "[";
        message += level;
        message += "]";

        // 添加报错文件名称
        message += "[";
        message += file_name;
        message += "]";

        // 添加报错行
        message += "[";
        message += std::to_string(line);
        message += "]";

        // 日志时间戳
        message += "[";
        message += TimeUtil::GetTimeStamp();
        message += "]";

        // 将message加到cout缓冲区中
        std::cout << message; // 这里不要加endl刷新，message才会暂存在cout中
        //

        return std::cout;
    }

// 开放式日志接口
// 用法：LOG(INFO) << "message" << "\n";  //后面加上"\n"刷新
#define LOG(level) log(#level, __FILE__, __LINE__) // 宏的参数前加#可以将这个参数以字符串的形式进行展示
}