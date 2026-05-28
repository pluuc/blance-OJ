#pragma once

/*
运行模块
*/

#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>

#include "../comm/util.hpp"
#include "../comm/log.hpp"

namespace ns_runner
{
    using namespace ns_util;
    using namespace ns_log;

    class Runner
    {
    public:
        Runner() {}
        ~Runner() {}

    public:
        // 设置进程占用资源大小的接口
        static void SetProcLimit(int _cpu_limit, int _mem_limit)
        {
            // 限制CPU时长
            struct rlimit cpu_rlimit;
            cpu_rlimit.rlim_cur = _cpu_limit;
            cpu_rlimit.rlim_max = RLIM_INFINITY;
            setrlimit(RLIMIT_CPU, &cpu_rlimit); // 设置cpu资源限制

            // 限制内存大小
            struct rlimit mem_rlimit;
            mem_rlimit.rlim_cur = _mem_limit * 1024; // 转换为KB
            mem_rlimit.rlim_max = RLIM_INFINITY;
            setrlimit(RLIMIT_AS, &mem_rlimit); // 设置cpu资源限制
        }

        // 运行时指明文件名即可，不需要带后缀
        /***************************************
         * 返回值 > 0 ：程序异常退出，也就是子进程退出时收到信号，返回值就是信号的编号
         * 返回值 = 0 ：程序正常执行完，运行结果保存在对应的临时文件中
         * 返回值 < 0 ：内部错误，比如下面的打开文件失败
         *
         * cpu_limit：该程序运行时，可以使用的最大cpu资源上限
         * mem_limit：该程序运行时，可以使用的最大内存大小(KB)
         ****************************************/

        // 只负责运行，收到的资源约束是由上层传来的参数决定的
        static int Run(const std::string &file_name, int cpu_limit, int mem_limit)
        {

            /******************************************
             * 程序运行的结果：
             * 1.代码跑完，结果正确
             * 2.代码跑完，结果不正确
             * 3.代码没有跑完，出现异常
             * Run只考虑代码代码是否跑完，不考虑是否正确
             * 结果是否正确，是由测试用例决定的
             *
             * 还需要知道可执行程序是什么
             * 一个程序在启动时，会有：
             * 标准输入：在OJ中一般不考虑，这里不做处理
             * 标准输出：程序运行完后，看到输出结果
             * 标准错误：如果代码运行出错，看到出错信息
             *
             ********************************************/

            // 运行程序需要的临时文件
            std::string _execute = PathUtil::Exe(file_name);   // 程序运行需要的可执行程序名称
            std::string _stdin = PathUtil::Stdin(file_name);   //
            std::string _stdout = PathUtil::Stdout(file_name); //
            std::string _stderr = PathUtil::Stderr(file_name); //

            // 打开运行程序需要的文件
            umask(0);
            int _stdin_fd = open(_stdin.c_str(), O_CREAT | O_RDONLY, 0644);
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_WRONLY, 0644);
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_WRONLY, 0644);

            // 打开失败
            if (_stdin_fd < 0 || _stdout_fd < 0 || _stderr_fd < 0)
            {
                LOG(ERROR) << "运行时打开临时文件失败" << "\n";
                return -1; // 表示打开文件失败
            }

            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(ERROR) << "运行时创建子进程失败" << "\n";
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2; // 代表创建子进程失败
            }
            else if (pid == 0) // 子进程去运行程序
            {
                // 重定向
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);

                SetProcLimit(cpu_limit, mem_limit); // 限制资源

                // 程序替换
                execl(_execute.c_str() /*要执行的文件*/, _execute.c_str() /*在命令行上如何执行*/, nullptr);
                exit(1);
            }
            else
            {
                // 父进程
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                int status = 0;           // 存放子进程的描述信息
                waitpid(pid, &status, 0); // 阻塞等待

                // 程序运行异常，一定是因为收到了信号
                LOG(INFO) << "运行完毕, info: " << (status & 0x7F) << "\n";
                return status & 0x7F;
            }
        }
    };

}