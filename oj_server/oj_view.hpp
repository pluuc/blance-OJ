#pragma once

#include <iostream>
#include <string>
#include <ctemplate/template.h>

// #include "oj_model.hpp"
#include "oj_modelsql.hpp"

namespace ns_view
{

    using namespace ns_model;

    const string template_path = "./template_html/"; // 要渲染的网页的路径

    class View
    {
    public:
        View() {}
        ~View() {}

    public:
        // 渲染全部题目信息到网页
        void AllExpandHtml(const vector<struct Question> &questions, string *html)
        {
            // 1.形成路径
            string src_html = template_path + "all_questions.html";
            // 2.形成数据字典 ----类似unordered_map的结构
            ctemplate::TemplateDictionary root("all_questions"); // 一个名为all_questions的数据字典
            for (auto &q : questions)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("question_list"); // 形成名为question_list的子字典
                sub->SetValue("number", q.number);
                sub->SetValue("title", q.title);
                sub->SetValue("star", q.star);
            }
            // 3.获取要被渲染的网页
            ctemplate::Template *ptl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            // 4.完成渲染功能
            ptl->Expand(html, &root);
        }

        // 渲染指定的题目信息到网页
        void OneExpandHtml(const struct Question &question, string *html)
        {
            // 1.形成路径
            string src_html = template_path + "one_question.html";
            // 2.形成数据字典
            ctemplate::TemplateDictionary root("one_question");
            // 将变量添加到
            root.SetValue("number", question.number);
            root.SetValue("title", question.title);
            root.SetValue("star", question.star);
            root.SetValue("desc", question.desc);
            root.SetValue("pre_code", question.header);

            // 3.获取要渲染的网页
            ctemplate::Template *ptl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            // 4.完成渲染功能
            ptl->Expand(html, &root);
        }
    };
}