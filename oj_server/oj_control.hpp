#pragma once

#include <iostream>
#include <string>
#include <mutex>
#include <cassert>
#include <fstream>
#include <vector>
#include <algorithm>
#include <jsoncpp/json/json.h>

#include "../comm/util.hpp"
#include "../comm/log.hpp"
// #include "oj_model.hpp"
#include "oj_modelsql.hpp"
#include "oj_view.hpp"
#include "../comm/httplib.h"

namespace ns_control
{
    using namespace std;
    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_model;
    using namespace ns_view;
    using namespace httplib;

    // 提供编译服务的主机
    class Machine
    {
    public:
        string ip;     // 编译服务器的ip
        int port;      // 编译服务器的port
        uint64_t load; // 编译服务器的负载数量
        /* 
        1. 这里的锁是为了让不同的任务互斥地改变编译服务的负载
        2. mutex是禁止拷贝的，所以用指针.防止online/offline在push_back时拷贝mutex
        3. push_back时会对mutex指针进行浅拷贝，有二次释放的风险，但是这里析构函数没有释放mutex指针，有内存泄漏风险*/
        mutex *mtx; 
    public:
        Machine() : ip(""), port(0), load(0), mtx(nullptr)
        {
        }
        ~Machine() {}

    public:
        // 增加主机负载
        void InLoad()
        {
            if (mtx)
                mtx->lock();
            ++load;
            if (mtx)
                mtx->unlock();
        }

        // 减少主机负载
        void DecLoad()
        {
            if (mtx)
                mtx->lock();
            --load;
            if (mtx)
                mtx->unlock();
        }

        // 离线时，负载清零
        void ResetLoad()
        {
            if (mtx)
                mtx->lock();
            load = 0;
            if (mtx)
                mtx->unlock();
        }

        // 获取主机负载
        uint64_t Load()
        {
            uint64_t _load;
            if (mtx)
                mtx->lock();
            _load = load;
            if (mtx)
                mtx->unlock();
            return _load;
        }
    };

    const string service_machine = "./conf/service_machine.conf"; // 配置文件位置

    // 负载均衡模块
    class LoadBlance
    {
    private:
        // 下标充当每台主机的id
        // 这里的成员会在创建时调用其默认构造
        vector<Machine> machines; // 可以提供编译服务的所有主机
        vector<int> online;       // 所有在线主机的id
        vector<int> offline;      // 所有离线主机的id
        mutex mtx;                // 保证LoadBlance的数据安全
    public:
        LoadBlance()
        {
            assert(LoadConf(service_machine));
        }

        ~LoadBlance() {}

    public:
        // 加载编译服务器的配置,创建machine对象
        bool LoadConf(const string &machine_conf)
        {
            ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(FATAL) << "加载" << machine_conf << "失败" << "\n";
                return false;
            }

            // 读取conf文件的内容，获取编译服务器的ip和port
            string line;
            while (getline(in, line))
            {
                vector<string> tokens;
                StringUtil::SplitString(line, &tokens, ":");
                if (tokens.size() != 2)
                {
                    LOG(WARNING) << "切分" << line << "失败" << "\n";
                    continue;
                }

                // 创建Machine对象
                Machine m;
                m.ip = tokens[0];
                m.port = atoi(tokens[1].c_str());
                m.load = 0;
                m.mtx = new mutex();

                online.push_back(machines.size()); // 加入到在线主机队列
                machines.push_back(m);             // 添加到主机队列
            }

            in.close();
            return true;
        }

        // id 输出型参数
        // m  输出型参数,编译主机的地址
        bool SmartChoice(int *id, Machine **m)
        {
            // 1.选择主机并更改主机的负载
            // 2.离线该主机
            mtx.lock();
            // 负载均衡的算法
            // 1.随机+hash
            // 2.轮询+hash
            int online_number = online.size();
            if (online_number == 0) // 在线主机数为0
            {
                mtx.unlock();
                LOG(FATAL) << "所有后端编译主机已离线,请立即维护..." << "\n";
                return false;
            }

            // 通过遍历的方式，找到负载最小的机器
            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = machines[online[0]].Load();
            for (int i = 1; i < online_number; i++)
            {
                uint64_t curr_load = machines[online[i]].Load();
                if (min_load > curr_load)
                {
                    min_load = curr_load;
                    *id = online[i];
                    *m = &machines[online[i]];
                }
            }
            mtx.unlock();
            return true;
        }

        void OfflineMachine(int which)
        {
            mtx.lock();
            // 遍历在线主机列表
            for (auto iter = online.begin(); iter != online.end(); iter++)
            {
                if (*iter == which)
                {
                    machines[which].ResetLoad();
                    // 找到要离线的主机
                    online.erase(iter);
                    offline.push_back(which);
                    break;
                }
            }
            mtx.unlock();
        }

        void OnlineMachine()
        {
            // 所有主机离线后统一上线
            mtx.lock();
            online.insert(online.end(), offline.begin(), offline.end());
            offline.erase(offline.begin(), offline.end());
            mtx.unlock();
            LOG(INFO) << "所有主机已重新上线" << "\n";
        }

        // for test打印在线主机列表
        void ShowMachine()
        {
            mtx.lock();
            cout << "在线主机列表：";
            for (auto &id : online)
            {
                cout << id << " ";
            }
            cout << endl;
            cout << "离线主机列表：";
            for (auto &id : offline)
            {
                cout << id << " ";
            }
            cout << endl;
            mtx.unlock();
        }
    };

    // 核心业务逻辑控制器
    class Control
    {
    private:
        Model model_;           // 提供后台数据
        View view_;             // 提供网页渲染功能
        LoadBlance load_blance; // 负载控制器
    public:
        Control() {}

        ~Control() {}

    public:
        // 重新上线所有主机
        void RecoveryMachine()
        {
            load_blance.OnlineMachine();
        }
        // 根据题目数据构建网页
        // html是输出型参数
        bool AllQuesutions(string *html)
        {
            bool ret = true;
            vector<struct Question> all;
            if (model_.GetAllQuestions(&all))
            {
                sort(all.begin(), all.end(), [](const struct Question &q1, const struct Question &q2)
                     { return atoi(q1.number.c_str()) < atoi(q2.number.c_str()); });
                // 获取题目信息成功，将全部题目信息构建成网页
                view_.AllExpandHtml(all, html);
            }
            else
            {
                *html = "获取题目失败，形成题目列表失败";
                ret = false;
            }
            return ret;
        }

        // 构建指定题目的网页
        bool Question(const string &number, string *html)
        {
            bool ret = true;
            struct Question q;
            if (model_.GetOneQuestion(number, &q))
            {
                // 获取指定题目信息成功，将指定题目信息构建成网页
                view_.OneExpandHtml(q, html);
            }
            else
            {

                *html = "指定题目 " + number + "不存在 ";
                ret = false;
            }
            return ret;
        }

        // 判题功能
        // in_json中是用户提交的代码和input
        //
        void Judge(const string &number, const string in_json, string *out_json)
        {

            // LOG(DEBUG) << in_json << " \nnumber: " << number << "\n"; // 用来调试看前端发来的请求

            // 0.根据题目编号拿到题目
            struct Question q;
            model_.GetOneQuestion(number, &q);

            // 1. 对in_json进行反序列化，得到题目id，用户提交的代码,input
            Json::Reader reader;
            Json::Value in_value;
            reader.parse(in_json, in_value); // 反序列化，解析出code，input
            string code = in_value["code"].asString();

            // 2. 重新拼接用户代码+测试代码，形成新的代码
            Json::Value compile_value;
            compile_value["code"] = code + "\n" + q.tail;
            compile_value["input"] = in_value["input"].asString();
            compile_value["cpu_limit"] = q.cpu_limit;
            compile_value["mem_limit"] = q.mem_limit;
            Json::FastWriter writer;
            string compile_string = writer.write(compile_value); // 将拼接好的代码序列化

            // 3. 选择负载最低的主机
            // 一直做选择，直到有主机可用，否则说明主机全部挂掉
            while (true)
            {
                int id = 0;
                Machine *m = nullptr;
                if (!load_blance.SmartChoice(&id, &m))
                {
                    break;
                }
                // 4. 发起http请求
                Client cli(m->ip, m->port); // 构建一个客户端，向选择好的主机发请求
                m->InLoad();                // 增加负载
                LOG(INFO) << "选择主机成功,主机id: " << id << " 详情：" << m->ip << ":" << m->port << "该主机负载: " << m->Load() << "\n";

                if (auto res = cli.Post("/compile_run", compile_string, "application/json;charset=utf-8"))
                {
                    // 5. 将结果赋给out_json
                    if (res->status == 200)
                    {
                        *out_json = res->body;
                        m->DecLoad();
                        LOG(INFO) << "请求编译运行服务成功..." << "\n";
                        break;
                    }
                    m->DecLoad();
                }
                else
                {
                    // 请求失败
                    LOG(ERROR) << "当前选择主机id: " << id << "详情：" << m->ip << ":" << m->port << "可能已离线" << "\n";
                    load_blance.OfflineMachine(id);
                    load_blance.ShowMachine(); // 调试
                }
            }
        }
    };
}