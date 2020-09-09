#include "nmApi.h"

bool_t nmIsNetworkAvailable()
{
    return TRUE;
}

status_t nmDevModuleInit()
{
    return OK;
}

uint32_t nmGetActiveNonVirtualGateway()
{
    return 0;
}

nmNetworkState_e nmGetNetworkState(nmNetType_e networkType)
{
    return NM_STATE_CONNECTED;
}

nmNetworkState_e nmGetNetworkState6(nmNetType_e networkType)
{
    return NM_STATE_CONNECTED;
}

status_t nmLinkPropertiesGet(nmNetType_e networkType, nmLinkProperties_t *linkProperties)
{
    return OK;
}

status_t nmNoneVirtualLinkPropertiesGet(nmNetType_e networkType, nmLinkProperties_t *linkProperties)
{
    return OK;
}

void nmShowNetworkInfo(nmNetType_e networkType)
{

}

nmLinkProperties6_t *nmGetLinkProperties6(nmNetType_e networkType)
{
    return NULL;
}

status_t networkUtilsIpConflictMonitorStop(const char *ifaceName)
{
    return 0;
}