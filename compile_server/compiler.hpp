#pragma once

/*
编译模块：只负责编译工作

将提交过来的代码生成临时文件，再对打开临时文件进行编译
*/

#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "../comm/util.hpp"
#include "../comm/log.hpp"

namespace ns_compiler
{

    using namespace ns_util; // 引入路径拼接功能
    using namespace ns_log;  // 引入日志功能

    // 提供编译服务的类
    class compiler
    {
    public:
        compiler() {}

        ~compiler() {}

        // 返回值：编译成功为true,否则为false
        // 输入的参数file_name为要编译的文件名称,没有后缀,编译时需要生成对应的文件名,
        // 形成的临时文件放在temp目录下
        // 1234 -> ./temp/1234.cpp
        // 1234 -> ./temp/1234.exe
        // 1234 -> ./temp/1234.stderr 标准错误
        static bool compile(const std::string file_name)
        {
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(ERROR) << "内部错误，创建子进程失败" << "\n";
                return false;
            }
            else if (pid == 0) // 子进程：调用编译器，完成对代码的编译工作
            {
                // 打开标准错误的文件
                umask(0);
                int _stderr = open(PathUtil::CompilerError(file_name).c_str(), O_CREAT | O_WRONLY, 0644);
                if (_stderr < 0)
                {
                    LOG(WARNING) << "没有成功形成stderr文件" << "\n";
                    exit(1);
                }

                // 重定向标准错误到_strdrr中
                dup2(_stderr, 2);

                // g++ -o target src -std=c++11
                // 程序替换
                execlp("g++", "g++", "-o", PathUtil::Exe(file_name).c_str(),
                       PathUtil::Src(file_name).c_str(), "-std=c++11", "-D", "COMPILER_ONLINE", nullptr);

                LOG(ERROR) << "启动编译器g++失败，可能有参数错误" << "\n";
                exit(2);
            }
            else
            {
                // 父进程
                waitpid(pid, nullptr, 0);
                // 判断编译是否成功,看是否生成了可执行程序
                if (FileUtil::IsFileExisits(PathUtil::Exe(file_name)))
                {
                    LOG(INFO) << PathUtil::Src(file_name) << " 编译成功" << "\n";
                    return true;
                }
            }
            LOG(ERROR) << "编译失败，没有形成可执行程序" << "\n";
            return false;
        }

    private:
    };
}