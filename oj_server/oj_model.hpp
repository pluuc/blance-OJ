#pragma once

//文件版本

// 根据题目list文件，加载所有的题目信息到内存中
// 主要用来和数据进行交互，对外提供访问数据的接口

#include <iostream>
#include <string>
#include <unordered_map>
#include <cassert>
#include <vector>
#include <fstream>

#include "../comm/util.hpp"
#include "../comm/log.hpp"

namespace ns_model
{
    using namespace std;
    using namespace ns_log;
    using namespace ns_util;

    struct Question
    {
        string number; // 题目唯一编号
        string title;  // 题目名称
        string star;   // 题目等级：简单 中等 困难
        int cpu_limit; // 题目时间要求
        int mem_limit; // 题目的空间要求
        string desc;   // 题目描述
        string header; // 题目预设给用户在线编辑器的代码
        string tail;   // 题目的测试用例，要和header进行拼接形成完整代码
    };

    const string questions_list = "./questions/questions.list"; // 题目列表的目录
    const string questions_path = "./questions/";               // 题库路径

    class Model
    {
    public:
        Model()
        {
            assert(LoadQuestionList(questions_list));
        }

        // 加载题目相关配置文件：questions/questions_list + 题目编号文件
        bool LoadQuestionList(const string &question_list)
        {
            ifstream in(question_list);
            if (!in.is_open())
            {
                LOG(FATAL) << "加载题库失败,请检查是否存在题库 " << "\n";
                return false;
            }

            // 按行读取
            string line;
            while (getline(in, line))
            {
                // 将每一行切分出具体的题目信息：编号 名称 等级 ....
                vector<string> tokens;
                StringUtil::SplitString(line, &tokens, " ");
                if (tokens.size() != 5) // 如果切分有问题，则继续切分
                {
                    LOG(WARNING) << "加载部分题目失败,请检查文件格式 " << "\n";
                    continue;
                }
                // 将切分好的各部分信息添加到对应结构体
                Question q;
                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = atoi(tokens[3].c_str());
                q.mem_limit = atoi(tokens[4].c_str());

                // 打开题目对应的相关文件：题目描述 预设代码 测试代码
                string path = questions_path; //
                path += q.number;
                path += "/";

                // 添加题目相关信息
                FileUtil::ReadFile(path + "desc.txt", &(q.desc), true);
                FileUtil::ReadFile(path + "header.cpp", &(q.header), true);
                FileUtil::ReadFile(path + "tail.cpp", &(q.tail), true);

                questions.insert({q.number, q});
            }

            LOG(INFO) << "加载题库成功 ..." << "\n";
            in.close();

            return true;
        }

        // 获取全部题目
        bool GetAllQuestions(vector<Question> *out)
        {
            if (questions.size() == 0)
            {
                LOG(ERROR) << "获取题库失败 " << "\n";
                return false;
            }
            // 将
            for (auto &q : questions)
            {
                out->push_back(q.second); //
            }
            return true;
        }
        // 获取一个题目
        bool GetOneQuestion(const string &number, Question *q)
        {
            const auto &iter = questions.find(number); // 返回的是迭代器位置
            if (iter == questions.end())
            {
                LOG(ERROR) << "用户获取题目失败,题目编号： " << number << "\n";
                return false;
            }
            (*q) = iter->second;
            return true;
        }
        ~Model() {}

    private:
        // 题目 ： 题目细节 的映射关系结构
        unordered_map<string, Question> questions;
    };
}