#pragma once

/*
编译+运行模块
将编译和运行组合起来

适配用户需求，定制协议字段
正确调用compile和run方法
 形成唯一文件名
*/

#include "compiler.hpp"
#include "runner.hpp"
#include "../comm/log.hpp"
#include "../comm/util.hpp"

#include <jsoncpp/json/json.h>
#include <signal.h>
#include <unistd.h>

namespace ns_compile_and_run
{

    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_runner;
    using namespace ns_compiler;

    class CompileAndRun
    {
    public:
        // 将数字转换为错误信息
        // code > 0:进程收到了信号导致崩溃
        // code < 0:整个过程出现非运行报错(代码为空,编译出错等)
        // code = 0:整个过程完成
        static std::string CodeToDesc(int code, std::string &file_name)
        {
            std::string desc;
            switch (code)
            {
            case 0:
                desc = "编译运行成功";
                break;
            case -1:
                desc = "提交代码为空";
                break;
            case -2:
                desc = "未知错误";
                break;
            case -3:
                FileUtil::ReadFile(PathUtil::CompilerError(file_name), &desc, true);
                break;
            case SIGABRT: // 6
                desc = "内存超过范围";
                break;
            case SIGXCPU: // 24
                desc = "CPU使用超时";
                break;
            case SIGFPE: // 8
                desc = "浮点数溢出";
                break;
            default:
                desc = "未知" + std::to_string(code);
                break;
            }
            return desc;
        }

        // 清理临时文件
        static void RemoveTempFile(const std::string &file_name)
        {
            // 清理文件的个数是不确定的，但是我们知道有哪些文件
            std::string _src = PathUtil::Src(file_name);
            if (FileUtil::IsFileExisits(_src))
            {
                unlink(_src.c_str());
            }

            std::string _compiler_error = PathUtil::CompilerError(file_name);
            if (FileUtil::IsFileExisits(_compiler_error))
            {
                unlink(_compiler_error.c_str());
            }

            std::string _execute = PathUtil::Exe(file_name);
            if (FileUtil::IsFileExisits(_execute))
            {
                unlink(_execute.c_str());
            }

            std::string _stdin = PathUtil::Stdin(file_name);
            if (FileUtil::IsFileExisits(_stdin))
            {
                unlink(_stdin.c_str());
            }
            std::string _stdout = PathUtil::Stdout(file_name);
            if (FileUtil::IsFileExisits(_stdout))
            {
                unlink(_stdout.c_str());
            }
            std::string _stderr = PathUtil::Stderr(file_name);
            if (FileUtil::IsFileExisits(_stderr))
            {
                unlink(_stderr.c_str());
            }
        }

        /************************************************
         * 输入：
         * code:用户自己提交的代码
         * input: 用户给自己提交代码对应的输入，这里不做处理
         * cpu_limit:时间要求
         * mem_limit:空间要求
         *
         *
         * 输出：
         * (必填)
         * status:状态码
         * reason:请求结果，如果出错，出错原因
         * (选填)
         * stdout:程序运行完的结果
         * stderr:如果程序运行完出错，错误结果
         * in_json内部存放的是：
         * {"code":"#include.... " ,"input","....","cpu_limit":1,"mem_limit":1024 }
         * out_jsoon：
         * {"status":"0","reason":"","stdout":"","stderr":"",}
         ************************************************/
        static void Start(const std::string &in_json, std::string *out_json)
        {
            // 反序列化
            Json::Value in_value;
            Json::Reader reader;

            reader.parse(in_json, in_value); // 将字符串中的内容放到in_value中

            // 提取代码,其他参数等
            std::string code = in_value["code"].asString();
            std::string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            int run_result = 0;  // 运行状态
            int status_code = 0; // 状态码
            Json::Value out_value;
            std::string file_name; // 内部需要生成的唯一文件名

            if (code.size() == 0) // 如果用户代码提交为空
            {

                status_code = -1; // 表示代码为空
                goto END;
            }

            // 形成唯一文件名，没有目录和后缀
            file_name = FileUtil::UniqFileName();

            // 形成临时Src文件
            if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
            {
                status_code = -2; // 表示未知错误
                goto END;
            }

            // 编译
            if (!compiler::compile(file_name))
            {
                status_code = -3; // 表示编译失败
                goto END;
            }

            // 运行
            run_result = Runner::Run(file_name, cpu_limit, mem_limit);
            if (run_result < 0)
            {
                status_code = -2; // 表示未知错误
                goto END;
            }
            else if (run_result > 0) // 运行出错，用户提交的代码有问题
            {
                // 程序运行崩溃
                status_code = run_result;
            }
            else // 运行成功
            {
                run_result = 0;
            }
        END:
            out_value["status"] = status_code;
            out_value["reason"] = CodeToDesc(status_code, file_name);
            if (status_code == 0) // 如果运行成功
            {
                // 整个编译运行都成功
                std::string _stdout;
                FileUtil::ReadFile(PathUtil::Stdout(file_name), &_stdout, true);
                out_value["stdout"] = _stdout;

                std::string _stderr;
                FileUtil::ReadFile(PathUtil::Stderr(file_name), &_stderr, true);
                out_value["stderr"] = _stderr;
            }

            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            // 清理生成的临时文件
            RemoveTempFile(file_name);
        }
    };
}