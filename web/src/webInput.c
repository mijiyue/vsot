/**
 * @file webInput.c
 * @brief vSot input 模块在网页上的接口
 * @author Candy 2018-12-04
 */

#include "webInput.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebInputLogName = "vsot.web.input";

/**
 * @brief 获取输入口个数
 */
void webInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    
    sprintf((char *)pOutputBuf, "%d", num);
}


