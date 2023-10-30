/**
 * @file webFunckey.c
 * @brief vSot funckey相关的API
 * @author Shawn 
 */
#include "webFunckey.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "uString.h"
#include "configApi.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_PFM_DESKTOP_CLICK 0
#define WEB_PFM_DIALER_CLICK  1
#define WEB_PFM_RINGING_CLICK 2
#define WEB_PFM_CALL_CLICK 3
#define WEB_PFM_DESKTOP_LONGPRESS_CLICK 4
#define WEB_PFM_ALERTING_CLICK 5

STATIC char *imWebFunckeyLogName = "vsot.web.funckey";

extern void webMultiKeyConfigRead(environment *pEnv, void *pHtmlOutputBuf, void *pObject, char *pArgs)
{
    int32_t value = 0;
    sbyte pTempString[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, sizeof(pTempString)))
    {
        value = atoi(pTempString);
    }
    else
    {
        return;
    }
    
    if (WEB_PFM_DESKTOP_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DESKTOP_CLICK);
    }
    else if (WEB_PFM_DIALER_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DIALER_CLICK);
    }
    else if (WEB_PFM_RINGING_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_RINGING_CLICK);
    }
    else if (WEB_PFM_CALL_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_CALL_CLICK);
    }
    else if (WEB_PFM_ALERTING_CLICK == value)
    {        
	    snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_ALERTING_CLICK);
    }
    else
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DESKTOP_LONGPRESS);
    }
    
    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, itemName, (char *)pHtmlOutputBuf, kMagicMarkupBufferSize);
  
    return;
}

extern RLSTATUS webMultiKeyConfigWrite(environment *pEnv, void *pDest, void *pHtmlInputBuf, sbyte *pArgs)
{
    int32_t value = 0;
    sbyte pTempString[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, sizeof(pTempString)))
    {
        value = atoi(pTempString);
    }
    else
    {
        return ERROR;
    }
    
    if (WEB_PFM_DESKTOP_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DESKTOP_CLICK);
    }
    else if (WEB_PFM_DIALER_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DIALER_CLICK);
    }
    else if (WEB_PFM_RINGING_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_RINGING_CLICK);
    }
    else if (WEB_PFM_CALL_CLICK == value)
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_CALL_CLICK);
    }
    else if (WEB_PFM_ALERTING_CLICK == value)
    {        
	    snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_ALERTING_CLICK);
    }
    else
    {
        snprintf(itemName, sizeof(itemName), "%s", CONFIG_PFM_DESKTOP_LONGPRESS);
    }
 
    return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, itemName, (char *)pHtmlInputBuf);
}


