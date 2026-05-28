#pragma once

/*
工具模块
*/
#include <iostream>
#include <string>
#include <vector>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/time.h>
#include <atomic>
#include <fstream>
#include <boost/algorithm/string.hpp> //引入boost字符串操作的库

namespace ns_util
{
    // 时间戳工具
    class TimeUtil
    {
    public:
        // 获取系统的时间戳
        static std::string GetTimeStamp()
        {
            struct timeval _time;                // 一个输出型参数，用来获取时间
            gettimeofday(&_time, nullptr);       // 第二个参数表示时区，这里置为nullptr
            return std::to_string(_time.tv_sec); // 累积的秒
        }

        // 获得毫秒时间戳
        static std::string GetTimeMs()
        {
            struct timeval _time;
            gettimeofday(&_time, nullptr);
            return std::to_string(_time.tv_sec * 1000 + _time.tv_usec / 1000);
        }
    };

    const std::string temp_path = "./temp/"; // 全局路径

    // 路径拼接工具
    class PathUtil
    {
    public:
        // 添加文件后缀
        static std::string AddSuffix(const std::string &file_name, const std::string &suffix)
        {
            std::string path_name = temp_path;
            path_name += file_name;
            path_name += suffix;
            return path_name;
        }

        //-------------编译时要有的临时文件-------------------
        // 构建源文件路径+后缀的完整文件名
        // 1234 -> 1234.cpp
        static std::string Src(const std::string &file_name)
        {
            return AddSuffix(file_name, ".cpp");
        }

        // 构建可执行程序的路径+后缀的完整文件名
        static std::string Exe(const std::string &file_name)
        {
            return AddSuffix(file_name, ".exe");
        }

        // 该程序对应的编译出错的文件路径+后缀
        static std::string CompilerError(const std::string &file_name)
        {
            return AddSuffix(file_name, ".compile_error");
        }

        //------------运行时需要有的临时文件-------------------
        // 标准输入要有的临时文件名
        static std::string Stdin(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdin");
        }
        // 标准输出要有的临时文件名
        static std::string Stdout(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stdout");
        }

        // 该程序对应的标准错误的文件路径+后缀的完整文件名
        static std::string Stderr(const std::string &file_name)
        {
            return AddSuffix(file_name, ".stderr");
        }
    };

    // 文件操作方法
    class FileUtil
    {
    public:
        // 判断文件是否存在
        static bool IsFileExisits(const std::string &path_name)
        {
            struct stat st; // 存放文件属性
            if (stat(path_name.c_str(), &st) == 0)
            {
                return true;
            }
            return false;
        }

        // 形成唯一文件名
        static std::string UniqFileName()
        {
            // 毫秒级时间戳+原子性递增唯一值：保证唯一性
            static std::atomic_uint id(0);
            id++;
            std::string ms = TimeUtil::GetTimeMs();
            std::string uniq_id = std::to_string(id);
            return ms + "_" + uniq_id;
        }

        // 向文件写入
        static bool WriteFile(const std::string &target, std::string &content)
        {
            std::ofstream out(target);
            if (!out.is_open())
            {
                return false;
            }
            out.write(content.c_str(), content.size());
            out.close();
            return true;
        }

        // 读取文件,keep表示是否保留\n
        static bool ReadFile(const std::string &target, std::string *content, bool keep = false)
        {
            (*content).clear();

            std::ifstream in(target);
            if (!in.is_open())
            {
                return false;
            }
            std::string line;
            // getline:按行读取，不会保存\n
            while (std::getline(in, line))
            {
                (*content) += line;
                (*content) += (keep ? "\n" : ""); // keep为true时保留\n
            }
            in.close();
            return true;
        }
    };

    // 字符串工具
    class StringUtil
    {
    public:
        /********************************
         * str:输入型参数，要切分的字符串
         * target:输出型参数，保存切分后的结果
         * sep:按照指定字符串进行切分
         *
         *
         ********************************/
        static void SplitString(const std::string &str, std::vector<std::string> *target, std::string sep)
        {
            // 第一个参数表示切分后存放在哪里
            // 第二个参数表示要切分的字符串
            // 第三个参数表示按照这个字符串切分
            // 第四个参数表示当有多个sep时是否保留多余的
            boost::split((*target), str, boost::is_any_of(sep), boost::algorithm::token_compress_on);
        }
    };
}