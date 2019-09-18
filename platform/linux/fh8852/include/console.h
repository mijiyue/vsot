/*
* @file console.h
* @brief 读取用户输入，解析后查找符号表执行对应函数。

* @author Tony 创建于2015年5月25日09:42:14
*/

#ifndef _CONSOLE_H_
#define _CONSOLE_H_

#include "coreBaseTypes.h"

/*
* @brief 将字符串形式的指令解析到参数列表里
* 各个参数间以空格为分隔，双引号内的空格或者转移字符不做分隔
*
* @param cmd 传进来的字符串形式的命令
* @return 分隔好的参数列表
*/
char **consoleParseCmd(char *cmd);

/*
* @brief 执行命令
*
* @param args 指令参数列表
* @param result 执行结果
*
* @return 执行结果，总是为OK
*/
int32_t consoleExecuteCmd(char **args, char *result);

/**
* @brief local console入口函数, 循环等待从命令行输入命令
*
* @return void
*/
void consoleInit();

#endif
