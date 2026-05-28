#pragma once

// MySQL版本

#include <iostream>
#include <string>
#include <unordered_map>
#include <cassert>
#include <vector>
#include <fstream>

#include "../comm/util.hpp"
#include "../comm/log.hpp"
// #include "include/mysql.h"
#include <mysql/mysql.h>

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
        string desc;   // 题目描述
        string header; // 题目预设给用户在线编辑器的代码
        string tail;   // 题目的测试用例，要和header进行拼接形成完整代码
        int cpu_limit; // 题目时间要求
        int mem_limit; // 题目的空间要求
    };

    const string oj_questions = "oj_questions"; // 表名称
    const string host = "123.56.66.142";
    const string user = "ljh";
    const string passwd = "8399207#jkl";
    const string db = "ojljh";
    const int port = 3306;

    class Model
    {
    public:
        Model()
        {
        }

        bool QueryMySql(const string &sql, vector<Question> *out)
        {
            // 创建数据库连接对象
            MYSQL *my = mysql_init(nullptr);

            // 建立数据库连接
            if (nullptr == mysql_real_connect(my, host.c_str(), user.c_str(), passwd.c_str(), db.c_str(), port, nullptr, 0))
            {
                LOG(FATAL) << "数据库连接失败" << "\n";
                return false;
            }
            LOG(INFO) << "数据库连接成功!" << "\n";

            // 设置连接的编码
            mysql_set_character_set(my, "utf8");

            // 执行sql语句
            if (0 != mysql_query(my, sql.c_str()))
            {
                LOG(WARNING) << sql << " excute error!" << "\n";
                return false;
            }

            // 转储查询结果到结果集
            MYSQL_RES *res = mysql_store_result(my);

            // 分析结果
            int rows = mysql_num_rows(res);   // 获取结果集行数
            int cols = mysql_num_fields(res); // 获取结果集列数

            Question q;
            for (int i = 0; i < rows; i++)
            {
                MYSQL_ROW row = mysql_fetch_row(res); // 获取结果集每一行数据
                q.number = row[0];
                q.title = row[1];
                q.star = row[2];
                q.desc = row[3];
                q.header = row[4];
                q.tail = row[5];
                q.cpu_limit = atoi(row[6]);
                q.mem_limit = atoi(row[7]);

                out->push_back(q);
            }

            // 释放结果集
            mysql_free_result(res);
            // 关闭数据库连接
            mysql_close(my);

            return true;
        }

        // 获取全部题目
        bool GetAllQuestions(vector<Question> *out)
        {
            string sql = "select * from ";
            sql += oj_questions;
            return QueryMySql(sql, out);
        }
        // 获取一个题目
        bool GetOneQuestion(const string &number, Question *q)
        {
            bool res = false;
            string sql = "select * from ";
            sql += oj_questions;
            sql += " where id=";
            sql += number;
            vector<Question> result;
            if (QueryMySql(sql, &result))
            {
                if (result.size() == 1)
                {
                    *q = result[0];
                    res = true;
                }
            }
            return res;
        }
        ~Model() {}
    };
}