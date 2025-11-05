#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "automatedApi.h"
#include "automatedConfig.h"
#include "automatedComm.h"
#include "automatedEgs.h"
#include "coreBaseTypes.h"


int32_t automatedEnable()
{
    /* 自动化测试功能开启, 注册api*/
}

int32_t automatedDisable()
{
    /* 自动化测试功能关闭, 注销api*/   
}

status_t automatedModuleInit(void)
{
    
    /* 初始化自动化测试配置 */
    automatedConfigInit();

    if (automatedConfigEnableGet())
    {
        /* 自动化测试功能开启 */
        automatedEnable();
    }

    return OK;
}

status_t automatedModuleUninit(void)
{
    /* 反初始化自动化测试配置 */
    automatedConfigUninit();
}