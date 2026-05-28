#include <iostream>
#include <signal.h>

#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control *ctrl_ptr = nullptr;

void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{

    signal(SIGQUIT, Recovery); //用发送(ctrl+\)信号的方式来使主机重新上线

    // 用户请求的路由功能
    Server svr;
    Control ctrl;

    ctrl_ptr = &ctrl;
    // 获取所有题目列表
    svr.Get("/all_questions", [&ctrl](const Request &req, Response &resp)
            {
                // 返回一张包含全部题目的html网页
                std::string html;
                ctrl.AllQuesutions(&html); // 带出一个包含全部题目列表的html网页
                resp.set_content(html, "text/html;charset=utf-8"); });

    // 用户根据题目编号来获取题目内容
    /// question/(\d+) 正则表达式，匹配题号
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp)
            {
                std::string number = req.matches[1]; // req.matches[1]是匹配到的题号
                std::string html;
                ctrl.Question(number, &html);
                resp.set_content(html, "text/html;charset=utf-8"); });

    // 用户提交代码，使用判题功能(1.测试用例 2.compile_run)
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp)
             {
                 std::string number = req.matches[1]; // req.matches[1]是匹配到的题号
                 std::string result_json;
                 ctrl.Judge(number, req.body, &result_json);
                 resp.set_content(result_json, "application/json;charset=utf-8");
                 // resp.set_content("判定第" + number + "题：  ", "text/plain;charset=utf-8");
             });

    svr.set_base_dir("./wwwroot");
    svr.listen("0.0.0.0", 8080);
    return 0;
}