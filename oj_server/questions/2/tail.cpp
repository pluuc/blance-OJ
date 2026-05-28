// 测试用例代码
// 下面的是为了在编写测试用例的时候不报错
#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

void test1()
{
    vector<int> v = {1, 2, 3, 4, 5, 6};
    // 定义临时对象来调用方法
    bool ret = Solution().isMin(v);
    if (ret)
    {
        std::cout << "通过测试用例1, 用例:{1, 2, 3, 4, 5, 6}   " << std::endl;
    }
    else
    {
        std::cout << "没有听过测试用例1,测试用例：{1, 2, 3, 4, 5, 6}" << std::endl;
    }
}

void test2()
{
    vector<int> v = {-1, -2, -3, -4, -5};
    // 定义临时对象来调用方法
    bool ret = Solution().isMin(v);
    if (ret)
    {
        std::cout << "通过测试用例1, 用例:{-1, -2, -3, -4, -5}  " << std::endl;
    }
    else
    {
        std::cout << "没有听过测试用例1,测试用例：{-1, -2, -3, -4, -5}" << std::endl;
    }
}

int main()
{
    test1();
    test2();
    return 0;
}