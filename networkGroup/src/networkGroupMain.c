/**
 * @file networkGroupMain.c
 * @brief 两线产品 PLC 网络分组模块入口
 */

#include "networkGroupApi.h"

#ifdef __NETWORK_GROUP_SUPPORT__

#include "networkGroupConfig.h"
#include "vSotBaseDefs.h"

STATIC char *gNetworkGroupMainLogName = "vsot.networkGroup.main";

void networkGroupModuleInit(void)
{
    if (OK != networkGroupConfigModuleInit())
    {
        vSotError(gNetworkGroupMainLogName, "config module init failed");
        return;
    }

    vSotDebug(gNetworkGroupMainLogName, "module init done");
}

void networkGroupModuleUninit(void)
{
    networkGroupPlcApplyCbRegister(NULL);
    networkGroupConfigModuleUninit();
}

#endif /* __NETWORK_GROUP_SUPPORT__ */
