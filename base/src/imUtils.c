/**
 * @file  imUtils.c
 * @brief 工具函数
 * @author Candy 2018-12-07
 */

#include "imUtils.h"
#include "uMem.h"
#include "uString.h"
#include "osaSocket.h"
#include "vSotBaseDefs.h"
#include "osa.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <dirent.h>


/**
 * @brief 检验字符串是否是IP地址
 * @pram string 要验证的字符串
 * @return 如果不是IP，返回-1
 */
int32_t imValidateIpFormat(char *string)
{
    char ipDotNumber[4];
    char *searchStart = NULL;
    char *index = NULL;
    char *endIndex = NULL;
    int32_t number = 0;
    int32_t i = 0;
    char newIpNumber[SOCK_IP_MAX_LEN] = {'\0'};
    
    
    if (string==NULL || strlen(string)==0)
    {
        return -1;
    }

    memset(newIpNumber, 0, sizeof(newIpNumber));
    uStrSafeCopy(newIpNumber, sizeof(newIpNumber), string);

    imChangeStarToDotFormat(newIpNumber);
    
#if 0
    searchStart = newIpNumber;
    for (i=0; i<4; i++)
    {
        memset(ipDotNumber, 0, 4);
        if (i < 3)
        {
            index  = strchr(searchStart, '.');
        }
        else
        {
            index = searchStart + strlen(searchStart);
        }

        if (index==NULL || (index-searchStart)<=0 || (index-searchStart)>3)
        {
            return -1;
        }

        uStrnSafeCopy(ipDotNumber, sizeof(ipDotNumber), searchStart, (index - searchStart));
        endIndex = NULL;
        number = strtol(ipDotNumber, &endIndex, 0);

        if (endIndex == NULL)
        {
            return -1;
        }

        if (*endIndex != '\0')
        {
            return -1;
        }

        if (number > 255)
        {
            return -1;
        }

        searchStart = index+1;
    }

    return inet_addr(newIpNumber);
#else
    
    if (sockIsValidAddr(newIpNumber))
    {
        return 0;
    }
    else
    {
        return -1;
    }
#endif
}



/**
 * @brief 检验号码是否是IP地址，可以是带端口的号码
 * @param number 要检查的号码
 * @return 如果不是IP 返回-1
 */
int32_t imNumberIsIp(char *number)
{
    int32_t ret = 0;
    char *str = NULL;
    char *pLeftBracket = NULL;
    char *pRightBracket = NULL;
    char ipStr[SOCK_IP_MAX_LEN];

    if (NULL == number)
    {
        return -1;
    }

    memset(ipStr, 0, sizeof(ipStr));
    str = strchr(number,':');

    pLeftBracket = strchr(number, '[');
    if (pLeftBracket)
    {
        pRightBracket = strchr(pLeftBracket, ']');
    }
    
    if (pLeftBracket && pRightBracket && pRightBracket>pLeftBracket)
    {
        if (str>pLeftBracket && str<pRightBracket)
        {
            str = strchr(pRightBracket+1, ':');
        }
    }
    
    if (str)
    {
        uStrnSafeCopy(ipStr, sizeof(ipStr), number, str-number);
    }
    else
    {
        snprintf(ipStr, sizeof(ipStr), "%s", number);
    }
    
    ret = imValidateIpFormat(ipStr);

    if (ret < 0)
    {
        vSotWarn("imUtils", "num=[%s] is ip? ret = %d", ipStr, ret);
    }
    
    return ret;
}


/**
 * @brief 将号码中的*转换为.
 */
void imChangeStarToDotFormat(char *number)
{
    int32_t i = 0;

    if (NULL == number)
    {
        return;
    }

    for (i=0; i<strlen(number); i++)
    {
        if (number[i] == '*')
        {
            number[i] = '.';
        }
    }
}

/**
 * @brief 解析172*16*5*33**5060格式的字符串为172.16.5.33:5060
 */
status_t imParseStarToIpFormat(char *string)
{
    char *temp = NULL;
    int32_t len = 0;
    int32_t i = 0;
    int32_t j = 0;

    if (NULL == string || 0 == strlen(string))
    {
        return ERROR;
    }

    temp = uStrGetCopy(string);
    if (NULL == temp)
    {
        return ERROR;
    }

    len = strlen(string);
    for (i=0, j=0; i<len; i++, j++)
    {
        if (('*' == temp[i]) && ('*' == temp[i+1]))
        {
            string[j] = ':';
            i++;
        }
        else if ('*' == temp[i])
        {
            string[j] = '.';
        }
        else
        {
            string[j] = temp[i];
        }
    }

    string[j] = '\0';

    uFree(temp);

    return OK;
}

/**
 * @brief 将字符串中的时间，解析成time_t值(从1970开始，到现在的秒数)
 * @param timeStr 需要解析的字符串时间，格式固定为: 时分，比如1530
 * 解析的时间单位是时分，秒数按0计算，即按15:30:00计算
 * @return 从1970开始，到现在的秒数
 */
time_t imParseTimeFromString(const char *timeStr)
{
    struct tm *tempTm = NULL;
    time_t curTime;
    char hour[4];
    char min[4];

    #if 0  /*临时注释掉*/
    if (4 != strlen(timeStr))
    {
        return 0;
    }
    #endif
    
    memset(hour, 0, sizeof(hour));
    memset(min, 0, sizeof(min));
    
    uStrnSafeCopy(hour, sizeof(hour), timeStr, 2);
    uStrnSafeCopy(min, sizeof(min), timeStr+2, 2);
    
    curTime = time((time_t*)NULL);
    tempTm = localtime(&curTime);  
    
    tempTm->tm_hour = atoi(hour);
    tempTm->tm_min = atoi(min);
    tempTm->tm_sec = 0;

    return mktime(tempTm);
}

/**
* @brief 将字符串中的时间，解析成time_t值(从1970开始，到现在的秒数)
* @param time, 用于保存解析后的值
* @param timeStr, 需要解析的字符串时间，格式固定为: 年月日时分，比如201208101530
* @return 从1970开始，到现在的秒数
*/
time_t imGetTimeFromString(const char *timeStr)
{   
    struct tm time;
    
    char year[8] = {'\0'};
    char month[4] = {'\0'};
    char day[4] = {'\0'};
    char hour[4] = {'\0'};
    char min[4] = {'\0'};

    if (12 != strlen(timeStr))
    {
        return 0;
    }

    memset(year, 0, sizeof(year));
    memset(month, 0, sizeof(month));
    memset(day, 0, sizeof(day));
    memset(hour, 0, sizeof(hour));
    memset(min, 0, sizeof(min));
    
    uStrnSafeCopy(year, sizeof(year), timeStr, 4);
    uStrnSafeCopy(month, sizeof(month), timeStr+4, 2);
    uStrnSafeCopy(day, sizeof(day), timeStr+6, 2);
    uStrnSafeCopy(hour, sizeof(hour), timeStr+8, 2);
    uStrnSafeCopy(min, sizeof(min), timeStr+10, 2);

    memset(&time, 0, sizeof(struct tm));
    time.tm_year = atoi(year)-1900;
    time.tm_mon = atoi(month)-1;
    time.tm_mday = atoi(day);
    time.tm_hour = atoi(hour);
    time.tm_min = atoi(min);

    return mktime(&time);
}

/*系统启动开始之后的秒数*/
unsigned long imTickGet()
{
    return (unsigned long)tickGet()/(unsigned long)sysClkRateGet();
}

void imTimetoStr(char *pOutputBuf, time_t date, int size)
{
    struct tm *tm;
    
    tm = localtime(&date);

    strftime(pOutputBuf, size, "%Y/%m/%d %X", tm);
}

bool_t imVerifyPathHasFile(char *path)
{
    DIR *dir = NULL;
    struct dirent *result = NULL;

    if(!path)
    {
        return FALSE;
    }
    
    dir = opendir(path);
    if(NULL != dir)
    {
        while((result = readdir(dir)) != NULL)
        {
            if(strcmp(result->d_name, ".") == 0 || strcmp(result->d_name, "..") == 0)
            {
                continue;
            }
            else
            {
                closedir(dir);
                return OK;
            }
        }
       
        closedir(dir);   
    }
   
    return ERROR;
}
