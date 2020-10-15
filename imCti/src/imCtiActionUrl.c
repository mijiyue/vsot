/**
 * @file imCtiActionUrl.c
 * @brief action url处理模块，根据action url配置，生成对应的url发出去
 * @author Shawn 2019-01-17
 */

#include "imCtiConfig.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "uMem.h"
#include "ctiApi.h"
#include "cfmActionUrlVar.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imCtiActionUrlLogName = "vsot.imCti.actionUrl";

/*
* @brief 负责将action 事件发送给cti线程
* @param type action url的类型
* @return 无
*/
void imCtiActionUrlMsgSendByType(imCtiActionUrlType_e type)
{
    char url[MAX_IMCTI_URL_LEN] = {'\0'};
    char newUrl[MAX_IMCTI_URL_LEN] = {'\0'};

    imCtiConfigActionUrlGet(type, url, MAX_IMCTI_URL_LEN-1);

    if (strlen(url) <= 0)
    {
        vSotWarn(imCtiActionUrlLogName, "get action url error!\n");
        return;
    }

    cfmActionUrlVarParseUrl(url, newUrl, MAX_IMCTI_URL_LEN-1, -1, 0, "", TRUE);
    ctiActionUrlWithoutParseMsgSend(newUrl);

    vSotDebug(imCtiActionUrlLogName, "action url message send.\n");
}


