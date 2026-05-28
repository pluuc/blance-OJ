#include <iostream>
#include <string>
#include <ctemplate/template.h>


// #include <sys/time.h>
// #include <sys/resource.h>
// #include <unistd.h>
// #include <signal.h>


int main()
{


    return 0;
}




/*
测试资源限制

限制资源后，因为资源不足，导致OS终止进程，是通过信号终止的
*/

// int main()
// {

//     // 限制CPU累计运行时长
//     // struct rlimit r;            // 资源限制的结构体，包含两个值
//     // r.rlim_cur = 1;             // 软限制，要限制的数量
//     // r.rlim_max = RLIM_INFINITY; // 硬限制(表示所能设置的资源最大上限)，设置为无穷
//     // setrlimit(RLIMIT_CPU, &r); //限制CPU

//     // while (1)
//     //     ;

//     // 限制开辟内存大小
//     struct rlimit r;
//     r.rlim_cur = 1024 * 1024 * 40; // 40M
//     r.rlim_max = RLIM_INFINITY;
//     setrlimit(RLIMIT_AS,&r); //限制申请空间大小

//     int count = 0; // 记录开辟的次数
//     while (true)
//     {
//         int *p = new int[1024 * 1024]; // 每次开辟1M
//         count++;
//         std::cout << "size: " << count << std::endl;
//         sleep(1);
//     }

//     return 0;
// }