#include <stdio.h>
#include <string.h>
#include "logApi.h"
#include "rtspServerApi.h"
#include "uString.h"

static char *rtspServerLogTag = "vsot.rtspServer";
/**
* @brief 清除RTSP 信息
* @param rtsp会话信息
* @return 
*/
void RTSPDiscardMsg(rtspSessionInfo_t *sessionInfo)
{
    if (sessionInfo)
    {
        if (sessionInfo->outSize > 0)    
        {                                     
            memset(sessionInfo->outBuffer, 0, RTSP_BUFFERSIZE+1);
            sessionInfo->outSize = 0;
        }
        memset(sessionInfo->recvBuffer, 0, RTSP_BUFFERSIZE+1);
        sessionInfo->recvSize = 0;
    }
}

/**
* @brief 判断当前rtsp协议是否有效
* @param rtsp会话信息
* @return 
*/
static int RTSPValidResponseMsg(rtspSessionInfo_t *sessionInfo)
{
    char uri[URL_LEN_MAX];
    int pcnt;   
    char method[32];
    char ver[32];
    char hdr[16] = {0};
    unsigned int seq = 0;
    
    memset(method, 0, sizeof(method));
    memset(uri, 0, sizeof(uri));
    memset(ver, 0, sizeof(ver));

    pcnt = sscanf(sessionInfo->recvBuffer, " %31s %511s %31s\r\n", method, uri, ver);
    if (!strncasecmp(ver, "RTSP/", 5))
    {
        return OK;
    }

    if (pcnt < 3)
    {
         return ERROR;
    }

    if (sessionInfo->rtspCseq != seq + 1) /*序列号错误，返回*/
    {
        logError(rtspServerLogTag, "Invalid sequence number returned in response.\n");
        return ERROR;
    }

    return ERROR;
}
/**
* @brief 判断RTSP方法是否有效
* @param rtsp会话信息
* @return 返回请求方法的ID，如果错误，返回-1 
*/
rtspCode_e RTSPValidateMethod(rtspSessionInfo_t *sessionInfo)
{
    char uri[URL_LEN_MAX];
    char method[32];
    char ver[32];
    int pcnt;   /* parameter count */
    char hdr[16] = {0};
    unsigned int seq = 0;
    rtspCode_e code = RTSP_ERROR;
    char *ptr = NULL;
    char *s8Str = NULL;
    uint32_t s32SessionID = 0;
    
    memset(method, 0, sizeof(method));
    memset(uri, 0, sizeof(uri));
    memset(ver, 0, sizeof(ver));

    if (!sessionInfo)
    {
        return code;
    }
    
    if (sessionInfo->recvBuffer[0] == '$')
    {
        logError(rtspServerLogTag,"sessionInfo recvBuffer is [ %s ]\n", sessionInfo->recvBuffer);
        return RTCP_OR_RTP_PACKET;
    }
    /*按照请求消息的格式解析消息的第一行*/
    if ( (pcnt = sscanf(sessionInfo->recvBuffer, " %31s %511s %31s\r\n", method, uri, ver)) != 3)
    {
        logError(rtspServerLogTag,"RTSP_validate_method recvBuffer is [ %s ]\n", sessionInfo->recvBuffer);
        return ERROR;
    }
    /*如果没有头标记，则错误*/
    ptr = strstr(sessionInfo->recvBuffer, HDR_CSEQ);
    if (!ptr)
    {
        return RTSP_ERROR;
    }
    sscanf(ptr, "CSeq: %ld", &seq);
    
    if (strcmp(method, RTSP_METHOD_STR_OPTIONS) == 0)
    {
        code = RTSP_METHOD_OPTIONS;
    }
    else if (strcmp(method, RTSP_METHOD_STR_DESCRIBE) == 0)
    {
        code = RTSP_METHOD_DESCRIBE;
    }
    else if (strcmp(method, RTSP_METHOD_STR_SETUP) == 0) 
    {
        code = RTSP_METHOD_SETUP;
    }
    else if (strcmp(method, RTSP_METHOD_STR_PLAY) == 0) 
    {
        code = RTSP_METHOD_PLAY;
    }
    else if (strcmp(method, RTSP_METHOD_STR_TEARDOWN) == 0) 
    {
        code = RTSP_METHOD_TEARDOWN;
    }
    else if (strcmp(method, RTSP_METHOD_STR_ANNOUNCE) == 0)
    {
        code = RTSP_METHOD_ANNOUNCE;
    }
    else if (strcmp(method, RTSP_METHOD_STR_GET_PARAMETERS) == 0)
    {
        code = RTSP_METHOD_GET_PARAMETERS;
    }    
    else if (strcmp(method, RTSP_METHOD_STR_PAUSE) == 0) 
    {
        code = RTSP_METHOD_PAUSE;
    }    
    else if (strcmp(method, RTSP_METHOD_STR_RECORD) == 0) 
    {
        code = RTSP_METHOD_RECORD;
    }
    else if (strcmp(method, RTSP_METHOD_STR_REDIRECT) == 0) 
    {
        code = RTSP_METHOD_REDIRECT;
    }
    else if (strcmp(method, RTSP_METHOD_STR_SET_PARAMETER) == 0) 
    {
        code = RTSP_METHOD_SET_PARAMETER;
    }
    
    if (code == RTSP_METHOD_SETUP || code == RTSP_METHOD_DESCRIBE || code == RTSP_METHOD_PLAY)
    {
        memset(sessionInfo->uri, 0, URL_LEN_MAX);
        uStrSafeCopy(sessionInfo->uri, URL_LEN_MAX, uri);
    }
    sessionInfo->rtspCseq = seq;
    return code;
}


void rtspServerMsgParse(rtspSessionInfo_t *sessionInfo)
{
    int op;
    rtspCode_e code = RTSP_ERROR;

    //logDebug(rtspServerLogTag,"%s\n", __FUNCTION__);
    if (!sessionInfo)
    {
        return;
    }
    op = RTSPValidResponseMsg(sessionInfo);     /*检查缓冲区的响应消息是否正确*/

    if (op == OK)
    {
        code = RTSPValidateMethod(sessionInfo);

        logDebug(rtspServerLogTag,"RTSP_validate_method is [ %d ]\n", code);

        if (code <= 0) 
        {
            logError(rtspServerLogTag,"Bad Request ");
            sendReply(400, NULL, sessionInfo);
        } 
        else
        {
            rtspServerSessionStateUpdate(sessionInfo, code);           /*进入到状态机*/
        }
    }               /*丢弃消息*/
}