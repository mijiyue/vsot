/**
 * @file webFdms.c
 * @brief vSot 设备给FDMS上报的位置相关信息在网页上的接口
 * @author Shawn 
 */
#include "webFdms.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "uString.h"
#include "configApi.h"
#include "rc_database.h"
#include "rcw_post.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_FDMS_INFO_LEN_MAX  64

STATIC char *imWebFdmsLogName = "vsot.web.fdms";

void webCommunityNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebFdmsLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void webFloorNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebFdmsLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FLOOR_NUM, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void webRoomNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebFdmsLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_ROOM_NUM, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

extern RLSTATUS webFdmsInfoWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char value[WEB_FDMS_INFO_LEN_MAX];
    
    memset(value, 0, sizeof(value));
    
    if (OK == CgiLookup(pEnv, "FDMS_CommunityName_RW", value, sizeof(value))) 
    {
        configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, value);
    }

    memset(value, 0, sizeof(value));
    if (OK == CgiLookup(pEnv, "FDMS_FloorNumber_RW", value, sizeof(value))) 
    {
        configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FLOOR_NUM, value);
    }

    memset(value, 0, sizeof(value));
    if (OK == CgiLookup(pEnv, "FDMS_RoomNumber_RW", value, sizeof(value))) 
    {
        configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_ROOM_NUM, value);
    }
    
    return OK;
}

