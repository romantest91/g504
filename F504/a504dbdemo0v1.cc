#include "../A504/a504dbdemo0v1.hh"

int main(int argc, char** argv)
{

#include "a504dbdemo0v1.hh"
#include <iostream>
#include <iomanip>

/* --------------------------------------------- */
/* DATABASE DEMO IMPLEMENTATION - 数据库演示程序实现
/* --------------------------------------------- */

using namespace db;

// 创建演示对象并运行
db::demo_t demo;
int result = demo.run_(argc, argv);
return result;

}
