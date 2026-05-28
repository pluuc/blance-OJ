// 测试用例代码
// 下面的是为了在编写测试用例的时候不报错
#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

void test1()
{
    // 定义临时对象来调用方法
    bool ret = Solution().isPalindrome(121);
    if (ret)
    {
        std::cout << "通过测试用例1, 用例:121   " << std::endl;
    }
    else
    {
        std::cout << "没有通过测试用例1,测试值121" << std::endl;
    }
}

void test2()
{
    // 定义临时对象来调用方法
    bool ret = Solution().isPalindrome(-10);
    if (!ret)
    {
        std::cout << "通过测试用例1, 用例:-10   " << std::endl;
    }
    else
    {
        std::cout << "没有通过测试用例1,测试值:-10" << std::endl;
    }
}

int main()
{
    test1();
    test2();
    return 0;
}