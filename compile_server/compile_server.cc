#include "compile_run.hpp"
#include "../comm/httplib.h"
#include "../comm/httplib.h"

using namespace ns_compile_and_run;
using namespace httplib;
/*
 *编译服务可能随时被多个用户请求，必须保证传递过来的code,形成源文件名称时，
 *具有唯一性，不然会相互影响
 */

void Usage(std::string proc)
{
    std::cerr << "Usage: " << "\n\t" << proc << " port" << std::endl;
}

//./compile_run port  为了让编译运行服务可以在多个机器上跑，要把端口号开放出来
int main(int argc, char *argv[])
{

    if (argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    //--------------------------for test-------------------------------------
    // client通过http发送来一个json string

    // // 模拟客户端请求的json串
    // std::string in_json;
    // Json::Value in_value;

    // // R"()" 创建原始字符串，保持字符串原貌，转移字符不用做处理
    // in_value["code"] = R"(
    // #include <iostream>
    // int main(){
    //     while(1);
    //     std::cout << "你可以看见我了" << std::endl;
    //     //aaaaaaaa
    //     return 0;
    // }
    // )";

    // in_value["input"] = " ";
    // in_value["cpu_limit"] = 1;
    // in_value["mem_limit"] = 10240*3;
    // Json::FastWriter writer;
    // in_json = writer.write(in_value); //序列化
    // std::cout << in_json << std::endl;

    // std::string out_json; //给客户端返回的json串
    // CompileAndRun::Start(in_json,&out_json);

    // std::cout << out_json << std::endl;

    //----------------------------------------------------------------------
    // 引入第三方的开源http库，直接将.h拷贝到当前工作目录即可
    /*****
     * httplib.h内部也是采用了原生线程库，需要加上编译选项-lpthread
     *
     *
     *
     *
     ******/

    Server svr; // 定义一个服务器对象

    // 注册GET请求方法
    // 第一个参数表示请求的路径，第二个lambda表达式表示当请求该路径时会执行的方法
    //  svr.Get("/hello",[](const Request &req,Response &resp){
    //      //设置响应内容
    //      resp.set_content("Hello cpp-httplib，你好 世界","text/plain;charset=utf-8"); //第一个参数是响应的内容，第二个是响应的格式(content-type)
    //  });

    svr.Post("/compile_run", [](const Request &req, Response &resp)
             {
        //用户请求的正文是我们需要的json字符串
        std::string in_json = req.body;
        std::string out_json;
        if(!in_json.empty()){
            CompileAndRun::Start(in_json,&out_json);
            resp.set_content(out_json,"application/json;charset=utf-8");//application/json返回格式用来告诉服务端消息主体是序列化后的 JSON 字符串
        } });
    svr.listen("0.0.0.0", std::stoi(argv[1])); // 启动http服务器

    return 0;
}