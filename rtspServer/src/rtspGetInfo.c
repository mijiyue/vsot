#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "logApi.h"
#include "rtspServerApi.h"
#include "uString.h"
#include "configApi.h"
#include "vSotConfigItem.h"
#include "uDigest.h"

static char *rtspGetIInfoLogTag = "vsot.rtspServer.Get.Infomation";

#define RTSP_REQUIRE_ONVIF_AUDIO_BACK_CHANNEL_VALUE "www.onvif.org/ver20/backchannel"
char *get_stat(int err)
{
    int i; 

    struct {
        char *token;
        int code;
    } status[] = {
        {
        "Continue", 100}, {
        "OK", 200}, {
        "Created", 201}, {
        "Accepted", 202}, {
        "Non-Authoritative Information", 203}, {
        "No Content", 204}, {
        "Reset Content", 205}, {
        "Partial Content", 206}, {
        "Multiple Choices", 300}, {
        "Moved Permanently", 301}, {
        "Moved Temporarily", 302}, {
        "Bad Request", 400}, {
        "Unauthorized", 401}, {
        "Payment Required", 402}, {
        "Forbidden", 403}, {
        "Not Found", 404}, {
        "Method Not Allowed", 405}, {
        "Not Acceptable", 406}, {
        "Proxy Authentication Required", 407}, {
        "Request Time-out", 408}, {
        "Conflict", 409}, {
        "Gone", 410}, {
        "Length Required", 411}, {
        "Precondition Failed", 412}, {
        "Request Entity Too Large", 413}, {
        "Request-URI Too Large", 414}, {
        "Unsupported Media Type", 415}, {
        "Bad Extension", 420}, {
        "Invalid Parameter", 450}, {
        "Parameter Not Understood", 451}, {
        "Conference Not Found", 452}, {
        "Not Enough Bandwidth", 453}, {
        "Session Not Found", 454}, {
        "Method Not Valid In This State", 455}, {
        "Header Field Not Valid for Resource", 456}, {
        "Invalid Range", 457}, {
        "Parameter Is Read-Only", 458}, {
        "Unsupported transport", 461}, {
        "Internal Server Error", 500}, {
        "Not Implemented", 501}, {
        "Bad Gateway", 502}, {
        "Service Unavailable", 503}, {
        "Gateway Time-out", 504}, {
        "RTSP Version Not Supported", 505}, {
        "Option not supported", 551}, {
        "Extended Error:", 911}, {
        NULL, -1}
    };

    for (i = 0; status[i].code != err && status[i].code != -1; ++i);
    {
        return status[i].token;
    }
}


int32_t getRtspSec(char* buf)
{
    char* buffer;
    char content[10];
    int32_t sec = 0;
    int pcnt = 0;

    if (buf == NULL || strlen(buf) == 0)
    {
        return ERROR;
    }

    if (strstr(buf, HDR_CSEQ) != NULL)
    {
        buffer = strstr(buf, HDR_CSEQ);

        if ((pcnt = sscanf(buffer,"%s %u\r\n", content, &sec)) != 2)
        {
            return ERROR;
        }
    }
    else
    {
        return ERROR;
    }


    return sec;
}

int32_t RtspRequireCheck(rtspSessionInfo_t *sessionInfo)
{
    char* buffer;
    char key[64] = {0};
    char value[64] = {0};
    int pcnt = 0;

    if (NULL == sessionInfo || 0 == strlen(sessionInfo->recvBuffer))
    {
        return ERROR;
    }

    if (strstr(sessionInfo->recvBuffer, HDR_REQUIRE) != NULL)
    {
        buffer = strstr(sessionInfo->recvBuffer, HDR_REQUIRE);

        if ((pcnt = sscanf(buffer,"%63[^:]: %255[^\r\n]", key, value)) != 2)
        {
            sessionInfo->rtspRequireType = RTSP_REQUIRE_INVALIDE;
            return ERROR;
        }
        
        if (0 == strcmp(value, RTSP_REQUIRE_ONVIF_AUDIO_BACK_CHANNEL_VALUE))
        {
            sessionInfo->rtspRequireType = RTSP_REQUIRE_ONVIF_AUDIO_BACKCHANNEL;
        }
    }
    else
    {
        if(sessionInfo->rtspRequireType != RTSP_NO_REQUIRE)
        {
            return ERROR;
        }
    }

    return OK;
}
/*
 *如果传入的URL非法，返回1，合法返回0，内部错误(如缓冲太小等)返回-1
 *填写对应的地址、端口号、文件名等参数变量，传出
 *
 */
rtspServerError_e parse_url(rtspSessionInfo_t *sessionInfo, char *file_name, size_t file_name_len)
{
    /* expects format '[rtsp://server[:port/]]filename' */
    rtspServerError_e ret = RTSP_SERVER_NOERROR;
    char uri[URL_LEN_MAX] = {0};
    char ip[64] = {0},site[128] = {0}, port[20] = {0};
    char *aSubStr = NULL;
    char *path_start = NULL;
    if (sessionInfo->uri == NULL || strlen(sessionInfo->uri) == 0)
    {
        return RTSP_SERVER_REQUEST_ERROR;
    }
    uStrSafeCopy(uri, URL_LEN_MAX, sessionInfo->uri);
    if (strncmp(uri, "rtsp://", 7) == 0) 
    {
        path_start = strchr(uri + 7, '/');
        if (path_start == NULL)
        {
            // 无路径，非法URL
            return RTSP_SERVER_REQUEST_ERROR;
        }
        // 提取路径（如/h264/stream.live0），去掉开头的/
        path_start++;
        if (strlen(path_start) == 0)
        {
            return RTSP_SERVER_REQUEST_ERROR;
        }
        // 复制路径到file_name（兼容域名/IP）
        uStrSafeCopy(file_name, file_name_len, path_start);
    }
    else
    {
        return RTSP_SERVER_REQUEST_ERROR;
    }
    
    /*取得序列号,并且必须有这个选项*/
    if (getRtspSec(sessionInfo->recvBuffer) < 0)
    {
        ret = RTSP_SERVER_REQUEST_ERROR;
    }

    if (ERROR == RtspRequireCheck(sessionInfo))
    {   
        ret = RTSP_SERVER_REQUIRE_INVALIDE;
    }

    return ret;
}

void generateSecureRandom(int length, unsigned char *buffer) 
{
    int32_t offset = 0, i;
    unsigned char nonce[length];

    int fd = open("/dev/urandom", O_RDONLY);
    if (fd == -1) {
        perror("open");
        return;
    }

    if (read(fd, nonce, length) != length) {
        perror("read");
        close(fd);
        return;
    }

    for (i =0; i < length; i++)
    {
        offset += sprintf(offset+buffer, "%02X", nonce[i]);
    }

    close(fd);
}

char* getRealm(rtspSessionInfo_t *sessionInfo)
{
    if (sessionInfo->rtspInfo.realm && strlen(sessionInfo->rtspInfo.realm))
    {
        return sessionInfo->rtspInfo.realm;
    }

    return RTSP_REALM_DEFAULT;
}

char* getDigestResponse(rtspSessionInfo_t *sessionInfo)
{

    char *realm = getRealm(sessionInfo);
    unsigned char sa[128]="", ra[128]="", na[128]="";
    unsigned char ha1[64]="", ha2[64]="", ha3[64]="";

    sprintf(sa, "%s:%s:%s", sessionInfo->serverUser, realm, sessionInfo->serverPwd);
    uDigestCalculateHex(sa, strlen(sa), ha1, 64);

    sprintf(ra, "%s:%s", sessionInfo->rtspInfo.method, sessionInfo->uri);
    uDigestCalculateHex(ra, strlen(ra), ha2, 64);

    sprintf(na, "%s:%s:%s", ha1, sessionInfo->rtspInfo.nonce, ha2);
    uDigestCalculateHex(na, strlen(na), ha3, 64);

    return ha3;
}


rtspServerError_e authenticationOK(rtspSessionInfo_t *sessionInfo)
{
    int32_t enableAuth = 0;
    char context[256] = {'\0'};
    char timeStr[32] = {'\0'};
    char responseBuf[32] = {'\0'};
    //char* revert = NULL, *digest = NULL;

    char newResponse[40];
    char username[USERNAME_LEN_MAX];
    char realm[200];
    char nonce[200];
    char method[40];
    char response[40];
    char url[URL_LEN_MAX]; 
    bool_t authCorrect = FALSE;

    memset(username, 0, sizeof(username));
    memset(realm, 0, sizeof(realm));
    memset(nonce, 0, sizeof(nonce));
    memset(method, 0, sizeof(method));
    memset(response, 0, sizeof(response));
    memset(url, 0, sizeof(url));

    
    enableAuth = configItemValueGetInteger(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_AUTH);
    if(enableAuth)
    {
        add_time_stamp(timeStr);
        snprintf(context, sizeof(context),"%s\r\nWWW-Authenticate: Digest realm=\"%s\", nonce=\"%s\"",timeStr,getRealm(sessionInfo), sessionInfo->rtspInfo.nonce);
        if (strstr(sessionInfo->recvBuffer, HDR_AUTH) == NULL || strstr(sessionInfo->recvBuffer, HDR_REPONSE) == NULL)
        {
            sendReply(401, context, sessionInfo);
            return RTSP_SERVER_AUTH_ERROR;
        }
        else
        {
            if (ERROR == tcpBufferAuthInfoGet(sessionInfo->recvBuffer, username, realm, nonce, method, url, response))
            {
                authCorrect = FALSE;
            }
            else if (strcmp(username, sessionInfo->serverUser) != 0)
            {
                authCorrect = FALSE;
            }
            else
            {
                memset(newResponse, 0, sizeof(newResponse));
                tcpDigestAuthResponseGet(newResponse, username, sessionInfo->serverPwd, realm, nonce, method, url);
                if (strncmp(newResponse, response, 32) == 0)
                {                
                    authCorrect = TRUE;
                }
                else
                {
                    authCorrect = FALSE;
                }
            }

            if (FALSE == authCorrect)
            {
                sendReply(401, context, sessionInfo);
                return RTSP_SERVER_AUTH_ERROR;
            }
        }
    }

    return RTSP_SERVER_NOERROR;
}
