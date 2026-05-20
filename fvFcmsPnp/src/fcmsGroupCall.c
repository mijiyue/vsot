#include "fcmsGroupCall.h"
#include "fcmsPnpDb.h"
#include "fcmsPnpMain.h"
#include "logApi.h"
#include "pfmContact.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "cfmApi.h"

#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>

char *gFcmsGroupCallLog = "fcmsPnp.groupCall";

/** UTF-8 高位字节掩码：用于判断名称是否包含中文。 */
#define FCMS_GROUP_CALL_UTF8_MASK_ASCII 0x80

/** 串行化 fcmsGroupCallDbSync、fcmsPnpGroupCallWriteToShareMem 及 MQTT 批写库；递归以允许外层持锁时再次进入写共享内存；WriteToShareMem 入锁为 trylock（非阻塞） */
pthread_mutex_t gFcmsGroupCallDataMutex;
bool_t gFcmsGroupCallMutexReady = FALSE;
typedef enum
{
    FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII = 1,
    FCMS_GROUP_CALL_CONTACT_SORT_MODE_ROOM_NUMBER,
    FCMS_GROUP_CALL_CONTACT_SORT_MODE_IMPORT_ORDER,
}fcmsGroupCallContactSortMode_e;

/** 群呼共享内存导出时的部署区域判定（仅供本文件，与库中是否存在楼栋条目联动） */
typedef enum
{
    FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_PUBLIC = 1,
    FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_NON_PUBLIC,
} fcmsGroupCallShareMemDeviceArea_e;

/* 群呼拨号目标字段：按策略从 DB 行中选择 ip、sipNumber 或房间自身 rule。 */
typedef enum
{
    FCMS_GROUP_CALL_DIAL_TARGET_IP = 1,
    FCMS_GROUP_CALL_DIAL_TARGET_SIP_NUMBER,
    FCMS_GROUP_CALL_DIAL_TARGET_RULE,
} fcmsGroupCallDialTarget_e;

typedef enum
{
    FCMS_GROUP_CALL_NAME_CATEGORY_NUMBER = 0,
    FCMS_GROUP_CALL_NAME_CATEGORY_ALPHA,
    FCMS_GROUP_CALL_NAME_CATEGORY_MIXED,
    FCMS_GROUP_CALL_NAME_CATEGORY_CHINESE,
    FCMS_GROUP_CALL_NAME_CATEGORY_OTHER,
}fcmsGroupCallNameCategory_e;

typedef enum
{
    FCMS_GROUP_CALL_SEGMENT_NONE = 0,
    FCMS_GROUP_CALL_SEGMENT_DIGIT,
    FCMS_GROUP_CALL_SEGMENT_ALPHA,
    FCMS_GROUP_CALL_SEGMENT_OTHER,
}fcmsGroupCallSegmentType_e;

/**
 * strcmp / qsort 三路比较：第一实参相对第二实参更小、相等、更大（与 C 库约定一致）。
 * 人为界定序时使用 ±1；经 strcmp 透传时仍可能为其它非零差值。
 */
typedef enum
{
    FCMS_GROUP_CALL_CMP_LT = -1,
    FCMS_GROUP_CALL_CMP_EQ = 0,
    FCMS_GROUP_CALL_CMP_GT = 1,
} fcmsGroupCallCmpResult_e;

/** 共享内存导出时顶层写入轮次：先楼栋/房间，再无父的非楼栋/房间条目 */
typedef enum
{
    FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_GROUP = 0,
    FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_STANDALONE,
} fcmsGroupCallShareMemRootPass_e;

STATIC int32_t gFcmsGroupCallShareMemSortMode = FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII;

STATIC int32_t fcmsGroupCallInfoShareMemCmp(const void *arg1, const void *arg2);
STATIC int32_t fcmsGroupCallInfoAsciiCmp(const void *arg1, const void *arg2);
STATIC int32_t fcmsGroupCallInfoRoomNumberCmp(const void *arg1, const void *arg2);
STATIC int32_t fcmsGroupCallInfoImportOrderCmp(const void *arg1, const void *arg2);
STATIC int32_t fcmsGroupCallInfoStableCmp(fcmsGroupCallEntry_t *info1, fcmsGroupCallEntry_t *info2);
STATIC bool_t fcmsGroupCallSortSeparatorCheck(char ch);
STATIC int32_t fcmsGroupCallNameCategoryGet(char *name);
STATIC void fcmsGroupCallNameNormalize(char *src, char *dst, int32_t dstLen);
STATIC int32_t fcmsGroupCallNormalizedDigitsCmp(char *value1, char *value2);
STATIC int32_t fcmsGroupCallNormalizedAlphaCmp(char *value1, char *value2);
STATIC bool_t fcmsGroupCallSegmentNext(char *src, int32_t *offset, char *segment, int32_t segmentLen,
                                      fcmsGroupCallSegmentType_e *segmentType);
STATIC int32_t fcmsGroupCallMixedSegmentCmp(char *name1, char *name2);
STATIC const char *fcmsGroupCallChineseSortKeyGet(fcmsGroupCallEntry_t *info);
STATIC int32_t fcmsGroupCallChineseNameCmp(fcmsGroupCallEntry_t *info1, fcmsGroupCallEntry_t *info2);
STATIC int32_t fcmsGroupCallInfoNameCmp(const void *arg1, const void *arg2);
STATIC void fcmsGroupCallShareMemInfoFill(fcmsPnpGroupCallShareMemInfo_t *dst,
                                         fcmsGroupCallEntry_t *src,
                                         int32_t childCount,
                                         pnpMqttCallMode_e callMode);
STATIC const char *fcmsGroupCallEntryDialNumberGetByTarget(fcmsGroupCallEntry_t *info,
                                                           fcmsGroupCallDialTarget_e dialTarget);
STATIC const char *fcmsGroupCallEntryDialNumberGetByMode(fcmsGroupCallEntry_t *info,
                                                         pnpMqttCallMode_e callMode);
STATIC fcmsGroupCallDialTarget_e fcmsGroupCallRoomDialTargetGet(fcmsGroupCallEntry_t *room,
                                                                pnpMqttCallMode_e callMode);
STATIC bool_t fcmsGroupCallShareMemRowShouldWrite(fcmsGroupCallEntry_t *info, int32_t deviceArea);
STATIC void fcmsGroupCallShareMemPromoteCloudRoomsForNonPublic(fcmsGroupCallEntry_t *infoList, int32_t dbSize);
STATIC void fcmsGroupCallShareMemMarkAncestors(fcmsGroupCallEntry_t *infoList, int32_t listSize, int32_t idx, bool_t *keep);
STATIC bool_t fcmsGroupCallNameContainsIgnoreCase(const char *name, const char *nameFilter);
STATIC void fcmsGroupCallShareMemInfoListFilterByName(fcmsGroupCallEntry_t *infoList, int32_t *pDbSize, const char *nameFilter);

STATIC status_t fcmsGroupCallDataMutexInit(void);
STATIC void fcmsGroupCallDataMutexDestroy(void);

/* 名称含中文时生成 alias，与联系人表规则一致，调用 convertContactAlias。 */
void fcmsGroupCallAliasBuildByName(const char *name, char *alias, int32_t aliasLen)
{
    int32_t i = 0;
    bool_t hasChinese = FALSE;

    if (NULL == name || NULL == alias || aliasLen <= 0)
    {
        return;
    }

    memset(alias, 0, (size_t)aliasLen);
    for (i = 0; '\0' != name[i]; i++)
    {
        if (0 != ((unsigned char)name[i] & FCMS_GROUP_CALL_UTF8_MASK_ASCII))
        {
            hasChinese = TRUE;
            break;
        }
    }
    if (FALSE == hasChinese)
    {
        return;
    }

    convertContactAlias((const unsigned char *)name, alias, (size_t)aliasLen);
}

/* 初始化可递归的群组呼叫数据互斥锁，供 DB 同步与共享内存导出串行化 */
STATIC status_t fcmsGroupCallDataMutexInit(void)
{
    pthread_mutexattr_t attr;
    int err = 0;

    if (TRUE == gFcmsGroupCallMutexReady)
    {
        return OK;
    }

    err = pthread_mutexattr_init(&attr);
    if (0 != err)
    {
        logError(gFcmsGroupCallLog, "%s: pthread_mutexattr_init failed err=%d", __FUNCTION__, err);
        return ERROR;
    }

    err = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    if (0 != err)
    {
        (void)pthread_mutexattr_destroy(&attr);
        logError(gFcmsGroupCallLog, "%s: pthread_mutexattr_settype failed err=%d", __FUNCTION__, err);
        return ERROR;
    }

    err = pthread_mutex_init(&gFcmsGroupCallDataMutex, &attr);
    (void)pthread_mutexattr_destroy(&attr);
    if (0 != err)
    {
        logError(gFcmsGroupCallLog, "%s: pthread_mutex_init failed err=%d", __FUNCTION__, err);
        return ERROR;
    }

    gFcmsGroupCallMutexReady = TRUE;
    return OK;
}

/* 销毁数据互斥锁并清除就绪标志 */
STATIC void fcmsGroupCallDataMutexDestroy(void)
{
    if (FALSE == gFcmsGroupCallMutexReady)
    {
        return;
    }

    (void)pthread_mutex_destroy(&gFcmsGroupCallDataMutex);
    gFcmsGroupCallMutexReady = FALSE;
}
/* 当前时间毫秒值（gettimeofday） */
long long fcmsGroupCallTimeMsGet(void)
{
    struct timeval tv = {0};

    gettimeofday(&tv, NULL);
    return ((long long)tv.tv_sec * 1000LL) + (tv.tv_usec / 1000LL);
}
/* qsort 用：按全局配置的排序模式分发到具体比较函数 */
STATIC int32_t fcmsGroupCallInfoShareMemCmp(const void *arg1, const void *arg2)
{
    switch (gFcmsGroupCallShareMemSortMode)
    {
        case FCMS_GROUP_CALL_CONTACT_SORT_MODE_ROOM_NUMBER:
            return fcmsGroupCallInfoRoomNumberCmp(arg1, arg2);
        case FCMS_GROUP_CALL_CONTACT_SORT_MODE_IMPORT_ORDER:
            return fcmsGroupCallInfoImportOrderCmp(arg1, arg2);
        case FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII:
        default:
            return fcmsGroupCallInfoAsciiCmp(arg1, arg2);
    }
}

/* ASCII 排序模式：先比展示名相关键，再用稳定次序打破平局 */
STATIC int32_t fcmsGroupCallInfoAsciiCmp(const void *arg1, const void *arg2)
{
    int32_t ret = 0;

    ret = fcmsGroupCallInfoNameCmp(arg1, arg2);
    if (0 != ret)
    {
        return ret;
    }

    return fcmsGroupCallInfoStableCmp((fcmsGroupCallEntry_t *)arg1, (fcmsGroupCallEntry_t *)arg2);
}

/* 「房间号」排序：按名称类别分段比较后再稳定次序 */
STATIC int32_t fcmsGroupCallInfoRoomNumberCmp(const void *arg1, const void *arg2)
{
    fcmsGroupCallEntry_t *info1 = (fcmsGroupCallEntry_t *)arg1;
    fcmsGroupCallEntry_t *info2 = (fcmsGroupCallEntry_t *)arg2;
    fcmsGroupCallNameCategory_e category1 = FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
    fcmsGroupCallNameCategory_e category2 = FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
    char normalized1[FCMS_GROUP_CALL_NAME_LEN * 2] = {0};
    char normalized2[FCMS_GROUP_CALL_NAME_LEN * 2] = {0};
    int32_t ret = 0;

    if (NULL == info1 || NULL == info2)
    {
        return fcmsGroupCallInfoStableCmp(info1, info2);
    }

    category1 = fcmsGroupCallNameCategoryGet(info1->name);
    category2 = fcmsGroupCallNameCategoryGet(info2->name);
    if (category1 != category2)
    {
        return (int32_t)category1 - (int32_t)category2;
    }

    switch (category1)
    {
        case FCMS_GROUP_CALL_NAME_CATEGORY_NUMBER:
            fcmsGroupCallNameNormalize(info1->name, normalized1, sizeof(normalized1));
            fcmsGroupCallNameNormalize(info2->name, normalized2, sizeof(normalized2));
            ret = fcmsGroupCallNormalizedDigitsCmp(normalized1, normalized2);
            break;
        case FCMS_GROUP_CALL_NAME_CATEGORY_ALPHA:
            fcmsGroupCallNameNormalize(info1->name, normalized1, sizeof(normalized1));
            fcmsGroupCallNameNormalize(info2->name, normalized2, sizeof(normalized2));
            ret = fcmsGroupCallNormalizedAlphaCmp(normalized1, normalized2);
            break;
        case FCMS_GROUP_CALL_NAME_CATEGORY_MIXED:
            ret = fcmsGroupCallMixedSegmentCmp(info1->name, info2->name);
            break;
        case FCMS_GROUP_CALL_NAME_CATEGORY_CHINESE:
            ret = fcmsGroupCallChineseNameCmp(info1, info2);
            break;
        case FCMS_GROUP_CALL_NAME_CATEGORY_OTHER:
        default:
            ret = strcmp(info1->name, info2->name);
            break;
    }

    if (0 != ret)
    {
        return ret;
    }

    return fcmsGroupCallInfoStableCmp(info1, info2);
}

/* 导入顺序排序：仅按 id/rule/parentRule/name 稳定比较 */
STATIC int32_t fcmsGroupCallInfoImportOrderCmp(const void *arg1, const void *arg2)
{
    fcmsGroupCallEntry_t *info1 = (fcmsGroupCallEntry_t *)arg1;
    fcmsGroupCallEntry_t *info2 = (fcmsGroupCallEntry_t *)arg2;

    return fcmsGroupCallInfoStableCmp(info1, info2);
}

/* 稳定次序：id、rule、parentRule、ip、sipNumber、alias、custom、name 依次 strcmp */
STATIC int32_t fcmsGroupCallInfoStableCmp(fcmsGroupCallEntry_t *info1, fcmsGroupCallEntry_t *info2)
{
    int32_t ret = 0;

    if (NULL == info1 && NULL == info2)
    {
        return FCMS_GROUP_CALL_CMP_EQ;
    }
    if (NULL == info1)
    {
        return FCMS_GROUP_CALL_CMP_LT;
    }
    if (NULL == info2)
    {
        return FCMS_GROUP_CALL_CMP_GT;
    }

    if (info1->id != info2->id)
    {
        return (info1->id < info2->id) ? FCMS_GROUP_CALL_CMP_LT : FCMS_GROUP_CALL_CMP_GT;
    }

    ret = strcmp(info1->rule, info2->rule);
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->parentRule, info2->parentRule);
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->ip, info2->ip);
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->sipNumber, info2->sipNumber);
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->alias, info2->alias);
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->custom, info2->custom);
    if (0 != ret)
    {
        return ret;
    }

    return strcmp(info1->name, info2->name);
}

STATIC const char *fcmsGroupCallEntryDialNumberGetByTarget(fcmsGroupCallEntry_t *info,
                                                           fcmsGroupCallDialTarget_e dialTarget)
{
    if (NULL == info)
    {
        return NULL;
    }

    switch (dialTarget)
    {
        case FCMS_GROUP_CALL_DIAL_TARGET_SIP_NUMBER:
            return ('\0' != info->sipNumber[0]) ? info->sipNumber : NULL;
        case FCMS_GROUP_CALL_DIAL_TARGET_IP:
            return ('\0' != info->ip[0]) ? info->ip : NULL;
        case FCMS_GROUP_CALL_DIAL_TARGET_RULE:
            return ('\0' != info->rule[0]) ? info->rule : NULL;
        default:
            return NULL;
    }
}

STATIC const char *fcmsGroupCallEntryDialNumberGetByMode(fcmsGroupCallEntry_t *info,
                                                         pnpMqttCallMode_e callMode)
{
    const char *dialNumber = NULL;

    if (NULL == info)
    {
        return NULL;
    }

    if (PNP_MQTT_CALL_MODE_CLOUD == callMode)
    {
        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(info, FCMS_GROUP_CALL_DIAL_TARGET_SIP_NUMBER);
        if (NULL != dialNumber)
        {
            return dialNumber;
        }

        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(info, FCMS_GROUP_CALL_DIAL_TARGET_IP);
        if (NULL != dialNumber)
        {
            return dialNumber;
        }
    }
    else
    {
        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(info, FCMS_GROUP_CALL_DIAL_TARGET_IP);
        if (NULL != dialNumber)
        {
            return dialNumber;
        }

        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(info, FCMS_GROUP_CALL_DIAL_TARGET_SIP_NUMBER);
        if (NULL != dialNumber)
        {
            return dialNumber;
        }
    }

    return fcmsGroupCallEntryDialNumberGetByTarget(info, FCMS_GROUP_CALL_DIAL_TARGET_RULE);
}

STATIC fcmsGroupCallDialTarget_e fcmsGroupCallRoomDialTargetGet(fcmsGroupCallEntry_t *room,
                                                                pnpMqttCallMode_e callMode)
{
    if (NULL == room || '\0' == room->rule[0])
    {
        return FCMS_GROUP_CALL_DIAL_TARGET_IP;
    }

    if (0 == strcmp(room->name, room->rule))
    {
        return (PNP_MQTT_CALL_MODE_CLOUD == callMode) ? FCMS_GROUP_CALL_DIAL_TARGET_SIP_NUMBER
                                                      : FCMS_GROUP_CALL_DIAL_TARGET_IP;
    }

    return (PNP_MQTT_CALL_MODE_CLOUD == callMode) ? FCMS_GROUP_CALL_DIAL_TARGET_RULE
                                                  : FCMS_GROUP_CALL_DIAL_TARGET_IP;
}

/* 名称规范化时跳过的分隔符：空格、下划线、连字符 */
STATIC bool_t fcmsGroupCallSortSeparatorCheck(char ch)
{
    return ('-' == ch || '_' == ch || ' ' == ch) ? TRUE : FALSE;
}

/* 将展示名归类为数字/字母/混合/中文/其它，供排序分支选择 */
STATIC int32_t fcmsGroupCallNameCategoryGet(char *name)
{
    int32_t i = 0;
    bool_t hasDigit = FALSE;
    bool_t hasAlpha = FALSE;
    bool_t hasOtherAscii = FALSE;

    if (NULL == name || 0 == strlen(name))
    {
        return FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
    }

    /* 名字中含高位为 1 的字节（如 UTF-8 汉字）则归为中文类，后续走中文排序 */
    for (i = 0; i < strlen(name); i++)
    {
        if ((unsigned char)name[i] & 0x80)
        {
            return FCMS_GROUP_CALL_NAME_CATEGORY_CHINESE;
        }
    }

    for (i = 0; i < strlen(name); i++)
    {
        if (isdigit((unsigned char)name[i]))
        {
            hasDigit = TRUE;
        }
        else if (isalpha((unsigned char)name[i]))
        {
            hasAlpha = TRUE;
        }
        else if (TRUE == fcmsGroupCallSortSeparatorCheck(name[i]))
        {
            continue;
        }
        else
        {
            hasOtherAscii = TRUE;
        }
    }

    if (TRUE == hasDigit && FALSE == hasAlpha && FALSE == hasOtherAscii)
    {
        return FCMS_GROUP_CALL_NAME_CATEGORY_NUMBER;
    }
    if (FALSE == hasDigit && TRUE == hasAlpha && FALSE == hasOtherAscii)
    {
        return FCMS_GROUP_CALL_NAME_CATEGORY_ALPHA;
    }
    if (TRUE == hasDigit || TRUE == hasAlpha)
    {
        return FCMS_GROUP_CALL_NAME_CATEGORY_MIXED;
    }

    return FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
}

/* 去掉分隔符，字母转大写，生成用于比较的标准化串 */
STATIC void fcmsGroupCallNameNormalize(char *src, char *dst, int32_t dstLen)
{
    int32_t srcIndex = 0;
    int32_t dstIndex = 0;

    if (NULL == src || NULL == dst || dstLen <= 0)
    {
        return;
    }

    memset(dst, 0, dstLen);
    for (srcIndex = 0; srcIndex < strlen(src) && dstIndex < (dstLen - 1); srcIndex++)
    {
        if (TRUE == fcmsGroupCallSortSeparatorCheck(src[srcIndex]))
        {
            continue;
        }

        if (isalpha((unsigned char)src[srcIndex]))
        {
            dst[dstIndex++] = (char)toupper((unsigned char)src[srcIndex]);
        }
        else
        {
            dst[dstIndex++] = src[srcIndex];
        }
    }
    dst[dstIndex] = '\0';
}

/* 规范化后数字串比较：去前导零后按长度与字典序 */
STATIC int32_t fcmsGroupCallNormalizedDigitsCmp(char *value1, char *value2)
{
    char *start1 = value1;
    char *start2 = value2;
    size_t len1 = 0;
    size_t len2 = 0;

    if (NULL == value1 || NULL == value2)
    {
        return strcmp(NULL == value1 ? "" : value1, NULL == value2 ? "" : value2);
    }

    while ('0' == *start1 && '\0' != *(start1 + 1))
    {
        start1++;
    }
    while ('0' == *start2 && '\0' != *(start2 + 1))
    {
        start2++;
    }

    len1 = strlen(start1);
    len2 = strlen(start2);
    if (len1 != len2)
    {
        return (len1 < len2) ? FCMS_GROUP_CALL_CMP_LT : FCMS_GROUP_CALL_CMP_GT;
    }

    return strcmp(start1, start2);
}

/* 规范化后字母串：先 strcmp，再按长度打破平局 */
STATIC int32_t fcmsGroupCallNormalizedAlphaCmp(char *value1, char *value2)
{
    int32_t ret = 0;
    size_t len1 = 0;
    size_t len2 = 0;

    if (NULL == value1 || NULL == value2)
    {
        return strcmp(NULL == value1 ? "" : value1, NULL == value2 ? "" : value2);
    }

    ret = strcmp(value1, value2);
    if (0 != ret)
    {
        return ret;
    }

    len1 = strlen(value1);
    len2 = strlen(value2);
    if (len1 != len2)
    {
        return (len1 < len2) ? FCMS_GROUP_CALL_CMP_LT : FCMS_GROUP_CALL_CMP_GT;
    }

    return FCMS_GROUP_CALL_CMP_EQ;
}

/* 从名称串当前偏移切下一段（数字/字母/其它）并推进 offset */
STATIC bool_t fcmsGroupCallSegmentNext(char *src, int32_t *offset, char *segment, int32_t segmentLen,
                                      fcmsGroupCallSegmentType_e *segmentType)
{
    int32_t index = 0;
    int32_t segIndex = 0;

    if (NULL == src || NULL == offset || NULL == segment || segmentLen <= 0 || NULL == segmentType)
    {
        return FALSE;
    }

    index = *offset;
    while ('\0' != src[index] && TRUE == fcmsGroupCallSortSeparatorCheck(src[index]))
    {
        index++;
    }

    if ('\0' == src[index])
    {
        *offset = index;
        *segmentType = FCMS_GROUP_CALL_SEGMENT_NONE;
        segment[0] = '\0';
        return FALSE;
    }

    memset(segment, 0, segmentLen);
    if (isdigit((unsigned char)src[index]))
    {
        *segmentType = FCMS_GROUP_CALL_SEGMENT_DIGIT;
        while ('\0' != src[index] && isdigit((unsigned char)src[index]) && segIndex < (segmentLen - 1))
        {
            segment[segIndex++] = src[index++];
        }
    }
    else if (isalpha((unsigned char)src[index]))
    {
        *segmentType = FCMS_GROUP_CALL_SEGMENT_ALPHA;
        while ('\0' != src[index] && isalpha((unsigned char)src[index]) && segIndex < (segmentLen - 1))
        {
            segment[segIndex++] = (char)toupper((unsigned char)src[index]);
            index++;
        }
    }
    else
    {
        *segmentType = FCMS_GROUP_CALL_SEGMENT_OTHER;
        segment[segIndex++] = src[index++];
    }

    segment[segIndex] = '\0';
    *offset = index;
    return TRUE;
}

/* 混合类名称：逐段类型一致时按段比较，否则按段类型优先级 */
STATIC int32_t fcmsGroupCallMixedSegmentCmp(char *name1, char *name2)
{
    int32_t offset1 = 0;
    int32_t offset2 = 0;
    fcmsGroupCallSegmentType_e type1 = FCMS_GROUP_CALL_SEGMENT_NONE;
    fcmsGroupCallSegmentType_e type2 = FCMS_GROUP_CALL_SEGMENT_NONE;
    char segment1[FCMS_GROUP_CALL_NAME_LEN] = {0};
    char segment2[FCMS_GROUP_CALL_NAME_LEN] = {0};
    bool_t hasSeg1 = FALSE;
    bool_t hasSeg2 = FALSE;
    int32_t ret = 0;
    char normalized1[FCMS_GROUP_CALL_NAME_LEN * 2] = {0};
    char normalized2[FCMS_GROUP_CALL_NAME_LEN * 2] = {0};

    if (NULL == name1 || NULL == name2)
    {
        return strcmp(NULL == name1 ? "" : name1, NULL == name2 ? "" : name2);
    }

    while (TRUE)
    {
        hasSeg1 = fcmsGroupCallSegmentNext(name1, &offset1, segment1, sizeof(segment1), &type1);
        hasSeg2 = fcmsGroupCallSegmentNext(name2, &offset2, segment2, sizeof(segment2), &type2);
        if (FALSE == hasSeg1 || FALSE == hasSeg2)
        {
            break;
        }

        if (type1 != type2)
        {
            if (FCMS_GROUP_CALL_SEGMENT_DIGIT == type1)
            {
                return FCMS_GROUP_CALL_CMP_LT;
            }
            if (FCMS_GROUP_CALL_SEGMENT_DIGIT == type2)
            {
                return FCMS_GROUP_CALL_CMP_GT;
            }
            return ((int32_t)type1 < (int32_t)type2) ? FCMS_GROUP_CALL_CMP_LT : FCMS_GROUP_CALL_CMP_GT;
        }

        if (FCMS_GROUP_CALL_SEGMENT_DIGIT == type1)
        {
            ret = fcmsGroupCallNormalizedDigitsCmp(segment1, segment2);
        }
        else if (FCMS_GROUP_CALL_SEGMENT_ALPHA == type1)
        {
            ret = fcmsGroupCallNormalizedAlphaCmp(segment1, segment2);
        }
        else
        {
            ret = strcmp(segment1, segment2);
        }

        if (0 != ret)
        {
            return ret;
        }
    }

    fcmsGroupCallNameNormalize(name1, normalized1, sizeof(normalized1));
    fcmsGroupCallNameNormalize(name2, normalized2, sizeof(normalized2));
    ret = strcmp(normalized1, normalized2);
    if (0 != ret)
    {
        return ret;
    }

    if (strlen(normalized1) != strlen(normalized2))
    {
        return (strlen(normalized1) < strlen(normalized2)) ? FCMS_GROUP_CALL_CMP_LT : FCMS_GROUP_CALL_CMP_GT;
    }

    return FCMS_GROUP_CALL_CMP_EQ;
}

/* 中文条目排序优先使用 alias；旧数据 alias 为空时回退 name。 */
STATIC const char *fcmsGroupCallChineseSortKeyGet(fcmsGroupCallEntry_t *info)
{
    if (NULL == info)
    {
        return "";
    }

    return ('\0' != info->alias[0]) ? info->alias : info->name;
}

/* 中文条目之间按 alias ASCII 排序；同 alias 时回退 name。 */
STATIC int32_t fcmsGroupCallChineseNameCmp(fcmsGroupCallEntry_t *info1, fcmsGroupCallEntry_t *info2)
{
    const char *sortKey1 = NULL;
    const char *sortKey2 = NULL;
    int32_t ret = 0;

    if (NULL == info1 || NULL == info2)
    {
        return strcmp((NULL == info1) ? "" : info1->name, (NULL == info2) ? "" : info2->name);
    }

    sortKey1 = fcmsGroupCallChineseSortKeyGet(info1);
    sortKey2 = fcmsGroupCallChineseSortKeyGet(info2);
    ret = strcmp(sortKey1, sortKey2);
    if (0 != ret)
    {
        return ret;
    }

    return strcmp(info1->name, info2->name);
}

/* 两条目展示名、rule、parentRule 字典序比较 */
STATIC int32_t fcmsGroupCallInfoNameCmp(const void *arg1, const void *arg2)
{
    fcmsGroupCallEntry_t *info1 = (fcmsGroupCallEntry_t *)arg1;
    fcmsGroupCallEntry_t *info2 = (fcmsGroupCallEntry_t *)arg2;
    fcmsGroupCallNameCategory_e category1 = FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
    fcmsGroupCallNameCategory_e category2 = FCMS_GROUP_CALL_NAME_CATEGORY_OTHER;
    int32_t ret = 0;

    if (NULL == info1 && NULL == info2)
    {
        return FCMS_GROUP_CALL_CMP_EQ;
    }
    if (NULL == info1)
    {
        return FCMS_GROUP_CALL_CMP_LT;
    }
    if (NULL == info2)
    {
        return FCMS_GROUP_CALL_CMP_GT;
    }

    category1 = fcmsGroupCallNameCategoryGet(info1->name);
    category2 = fcmsGroupCallNameCategoryGet(info2->name);
    if (FCMS_GROUP_CALL_NAME_CATEGORY_CHINESE == category1
        && FCMS_GROUP_CALL_NAME_CATEGORY_CHINESE == category2)
    {
        ret = fcmsGroupCallChineseNameCmp(info1, info2);
    }
    else
    {
        ret = strcmp(info1->name, info2->name);
    }
    if (0 != ret)
    {
        return ret;
    }

    ret = strcmp(info1->rule, info2->rule);
    if (0 != ret)
    {
        return ret;
    }

    return strcmp(info1->parentRule, info2->parentRule);
}

/* 导出共享内存时是否写入该行：本地全写；云端按公区/非公区与子类型过滤 */
STATIC bool_t fcmsGroupCallShareMemRowShouldWrite(fcmsGroupCallEntry_t *info, int32_t deviceArea)
{
    if (NULL == info)
    {
        return FALSE;
    }

    if (FCMS_PNP_SOURCE_CLOUD != info->source)
    {
        return TRUE;
    }

    if (FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_PUBLIC == deviceArea)
    {
        return (FALSE == fcmsGroupCallDbInfoIsChildType(info));
    }

    if (FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_NON_PUBLIC == deviceArea)
    {
        return (FCMS_GROUP_CALL_TYPE_BUILDING != info->type);
    }

    return (FALSE == fcmsGroupCallDbInfoIsChildType(info));
}

/* 非公区：若云端房间能匹配到云端楼栋，则清空 parentRule 以提升为顶层展示 */
STATIC void fcmsGroupCallShareMemPromoteCloudRoomsForNonPublic(fcmsGroupCallEntry_t *infoList, int32_t dbSize)
{
    int32_t i = 0;
    int32_t p = 0;

    if (NULL == infoList || dbSize <= 0)
    {
        return;
    }

    for (i = 0; i < dbSize; i++)
    {
        if (FCMS_PNP_SOURCE_CLOUD != infoList[i].source
            || FCMS_GROUP_CALL_TYPE_ROOM != infoList[i].type
            || 0 == strlen(infoList[i].parentRule))
        {
            continue;
        }

        for (p = 0; p < dbSize; p++)
        {
            if (FCMS_PNP_SOURCE_CLOUD != infoList[p].source
                || FCMS_GROUP_CALL_TYPE_BUILDING != infoList[p].type)
            {
                continue;
            }
            if (0 != strcmp(infoList[p].rule, infoList[i].parentRule))
            {
                continue;
            }

            infoList[i].parentRule[0] = '\0';
            break;
        }
    }
}

/* 沿 parentRule 链向上标记祖先节点保留，用于按名称筛选时保留整棵分支 */
STATIC void fcmsGroupCallShareMemMarkAncestors(fcmsGroupCallEntry_t *infoList, int32_t listSize, int32_t idx, bool_t *keep)
{
    int32_t p = 0;

    if (NULL == infoList || NULL == keep || listSize <= 0)
    {
        return;
    }

    while (idx >= 0 && idx < listSize && 0 != strlen(infoList[idx].parentRule))
    {
        int32_t found = -1;

        for (p = 0; p < listSize; p++)
        {
            if (infoList[p].source != infoList[idx].source)
            {
                continue;
            }
            if (0 == strcmp(infoList[p].rule, infoList[idx].parentRule))
            {
                found = p;
                break;
            }
        }

        if (-1 == found)
        {
            break;
        }

        keep[found] = TRUE;
        idx = found;
    }
}

/* 名称筛选按子串忽略大小写匹配。 */
STATIC bool_t fcmsGroupCallNameContainsIgnoreCase(const char *name, const char *nameFilter)
{
    size_t i = 0;
    size_t j = 0;

    if (NULL == name || NULL == nameFilter)
    {
        return FALSE;
    }
    if ('\0' == nameFilter[0])
    {
        return TRUE;
    }

    for (i = 0; '\0' != name[i]; i++)
    {
        for (j = 0; '\0' != nameFilter[j]; j++)
        {
            if ('\0' == name[i + j])
            {
                return FALSE;
            }
            if (tolower((unsigned char)name[i + j]) != tolower((unsigned char)nameFilter[j]))
            {
                break;
            }
        }
        if ('\0' == nameFilter[j])
        {
            return TRUE;
        }
    }

    return FALSE;
}

/* 仅保留 name/alias 子串匹配 nameFilter 的项及其祖先，就地压缩列表 */
STATIC void fcmsGroupCallShareMemInfoListFilterByName(fcmsGroupCallEntry_t *infoList, int32_t *pDbSize, const char *nameFilter)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    int32_t dst = 0;
    bool_t *keep = NULL;

    if (NULL == pDbSize || NULL == infoList)
    {
        return;
    }

    dbSize = *pDbSize;
    if (dbSize <= 0 || NULL == nameFilter || '\0' == nameFilter[0])
    {
        return;
    }

    keep = (bool_t *)calloc((size_t)dbSize, sizeof(bool_t));
    if (NULL == keep)
    {
        logError(gFcmsGroupCallLog, "%s: calloc keep failed. dbSize[%d]", __FUNCTION__, dbSize);
        return;
    }

    for (i = 0; i < dbSize; i++)
    {
        if (TRUE == fcmsGroupCallNameContainsIgnoreCase(infoList[i].name, nameFilter)
            || ('\0' != infoList[i].alias[0]
                && TRUE == fcmsGroupCallNameContainsIgnoreCase(infoList[i].alias, nameFilter)))
        {
            keep[i] = TRUE;
            fcmsGroupCallShareMemMarkAncestors(infoList, dbSize, i, keep);
        }
    }

    dst = 0;
    for (i = 0; i < dbSize; i++)
    {
        if (TRUE != keep[i])
        {
            continue;
        }
        if (dst != i)
        {
            infoList[dst] = infoList[i];
        }
        dst++;
    }

    *pDbSize = dst;
    free(keep);
}

/* 将内存条目拷贝到共享内存结构体并写入 childCount */
STATIC void fcmsGroupCallShareMemInfoFill(fcmsPnpGroupCallShareMemInfo_t *dst,
                                         fcmsGroupCallEntry_t *src,
                                         int32_t childCount,
                                         pnpMqttCallMode_e callMode)
{
    const char *dialNumber = NULL;

    if (NULL == dst || NULL == src)
    {
        return;
    }

    memset(dst, 0, sizeof(*dst));
    dst->childCount = childCount;
    dst->type = src->type;
    dst->source = src->source;
    dst->sipLine = src->sipLine;
    snprintf(dst->name, sizeof(dst->name), "%s", src->name);
    if (FCMS_GROUP_CALL_TYPE_BUILDING == src->type || FCMS_GROUP_CALL_TYPE_ROOM == src->type)
    {
        snprintf(dst->rule, sizeof(dst->rule), "%s", src->rule);
    }
    else
    {
        dialNumber = fcmsGroupCallEntryDialNumberGetByMode(src, callMode);
        snprintf(dst->rule, sizeof(dst->rule), "%s", (NULL != dialNumber) ? dialNumber : src->rule);
    }
    snprintf(dst->parentRule, sizeof(dst->parentRule), "%s", src->parentRule);
}

/* 将 DB 群组呼叫列表排序、过滤后写入 mmap 共享内存文件，供 UI 等进程读取 */
status_t fcmsPnpGroupCallWriteToShareMem(const char *nameFilter)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    int32_t j = 0;
    int32_t writeCount = 0;
    int32_t childCount = 0;
    int32_t parentIndex = 0;
    int32_t fd = -1;
    fcmsGroupCallShareMemRootPass_e rootPass = FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_GROUP;
    int32_t deviceArea = FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_NON_PUBLIC;
    size_t mapSize = 0;
    void *mapAddr = NULL;
    bool_t *writtenFlag = NULL;
    fcmsGroupCallEntry_t *infoList = NULL;
    fcmsPnpGroupCallShareMemHeader_t *header = NULL;
    fcmsPnpGroupCallShareMemInfo_t *shareInfo = NULL;
    status_t status = OK;
    long long totalStartMs = 0;
    long long prepToFilterCostMs = 0;
    pnpMqttCallMode_e callMode = PNP_MQTT_CALL_MODE_LOCAL;

    if (FALSE == gFcmsGroupCallMutexReady)
    {
        logError(gFcmsGroupCallLog, "%s: mutex not initialized", __FUNCTION__);
        return ERROR;
    }

    if (0 != pthread_mutex_trylock(&gFcmsGroupCallDataMutex))
    {
        logWarn(gFcmsGroupCallLog, "%s: group call busy, skip export (non-blocking)", __FUNCTION__);
        return ERROR;
    }

    totalStartMs = fcmsGroupCallTimeMsGet();
    callMode = fcmsPnpCallModeGet();

    dbSize = fcmsGroupCallDbListTotalGet();
    if (dbSize < 0)
    {
        logError(gFcmsGroupCallLog, "%s: invalid dbSize[%d]", __FUNCTION__, dbSize);
        status = ERROR;
        goto cleanup;
    }

    if (dbSize > 0)
    {
        char sortModeCfg[16] = {0};
        int32_t sortMode = FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII;
        fcmsGroupCallEntry_t areaProbeRow;

        /* 读取 UI 联系人排序配置到全局，供导出共享内存时 qsort 比较回调使用，非法枚举回退 ASCII */
        configItemValueGetWithLen(CONFIG_UI_MODULE, NULL, CONFIG_UI_CONTACT_SORT_MODE, sortModeCfg, sizeof(sortModeCfg));
        if (0 != strlen(sortModeCfg))
        {
            sortMode = atoi(sortModeCfg);
        }
        if (sortMode < FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII
            || sortMode > FCMS_GROUP_CALL_CONTACT_SORT_MODE_IMPORT_ORDER)
        {
            sortMode = FCMS_GROUP_CALL_CONTACT_SORT_MODE_ASCII;
        }
        gFcmsGroupCallShareMemSortMode = sortMode;
        /* 库中存在 type 为楼栋(FCMS_GROUP_CALL_TYPE_BUILDING) 的条目视为公共区域，否则为非公共区域 */
        deviceArea = FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_NON_PUBLIC;
        for (i = 0; i < dbSize; i++)
        {
            memset(&areaProbeRow, 0, sizeof(areaProbeRow));
            if (OK == fcmsGroupCallDbInfoGetByIndex(i, &areaProbeRow)
                && FCMS_GROUP_CALL_TYPE_BUILDING == areaProbeRow.type)
            {
                deviceArea = FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_PUBLIC;
                break;
            }
        }
        infoList = (fcmsGroupCallEntry_t *)malloc(sizeof(fcmsGroupCallEntry_t) * dbSize);
        if (NULL == infoList)
        {
            logError(gFcmsGroupCallLog, "%s: alloc failed. dbSize[%d]", __FUNCTION__, dbSize);
            status = ERROR;
            goto cleanup;
        }

        memset(infoList, 0, sizeof(fcmsGroupCallEntry_t) * dbSize);
        for (i = 0; i < dbSize; i++)
        {
            if (OK != fcmsGroupCallDbInfoGetByIndex(i, &infoList[i]))
            {
                memset(&infoList[i], 0, sizeof(fcmsGroupCallEntry_t));
            }
        }

        if (FCMS_GROUP_CALL_SHARE_MEM_DEVICE_AREA_NON_PUBLIC == deviceArea)
        {
            fcmsGroupCallShareMemPromoteCloudRoomsForNonPublic(infoList, dbSize);
        }
        prepToFilterCostMs = fcmsGroupCallTimeMsGet() - totalStartMs;
        fcmsGroupCallShareMemInfoListFilterByName(infoList, &dbSize, nameFilter);
        if (dbSize > 0)
        {
            writtenFlag = (bool_t *)calloc((size_t)dbSize, sizeof(bool_t));
            if (NULL == writtenFlag)
            {
                logError(gFcmsGroupCallLog, "%s: writtenFlag alloc failed. dbSize[%d]", __FUNCTION__, dbSize);
                status = ERROR;
                goto cleanup;
            }
            qsort(infoList, (size_t)dbSize, sizeof(fcmsGroupCallEntry_t), fcmsGroupCallInfoShareMemCmp);
        }
    }

    mapSize = sizeof(fcmsPnpGroupCallShareMemHeader_t)
        + ((dbSize > 0) ? (sizeof(fcmsPnpGroupCallShareMemInfo_t) * dbSize) : 0);
    fd = open(FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH, O_RDWR | O_CREAT, 0666);
    if (fd < 0)
    {
        logError(gFcmsGroupCallLog, "%s: open[%s] failed. errno[%d]",
                 __FUNCTION__, FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH, errno);
        status = ERROR;
        goto cleanup;
    }

    if (0 != ftruncate(fd, (off_t)mapSize))
    {
        logError(gFcmsGroupCallLog, "%s: ftruncate[%s] failed. errno[%d]",
                 __FUNCTION__, FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH, errno);
        status = ERROR;
        goto cleanup;
    }

    mapAddr = mmap(NULL, mapSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (MAP_FAILED == mapAddr)
    {
        logError(gFcmsGroupCallLog, "%s: mmap[%s] failed. errno[%d]",
                 __FUNCTION__, FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH, errno);
        mapAddr = NULL;
        status = ERROR;
        goto cleanup;
    }

    memset(mapAddr, 0, mapSize);
    header = (fcmsPnpGroupCallShareMemHeader_t *)mapAddr;
    header->total = 0;
    shareInfo = (fcmsPnpGroupCallShareMemInfo_t *)((char *)mapAddr + sizeof(*header));

    for (rootPass = FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_GROUP;
         rootPass <= FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_STANDALONE;
         rootPass++)
    {
        for (i = 0; i < dbSize; i++)
        {
            if (0 != strlen(infoList[i].parentRule))
            {
                continue;
            }
            if (FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_GROUP == rootPass
                && infoList[i].type > FCMS_GROUP_CALL_TYPE_ROOM)
            {
                continue;
            }
            if (FCMS_GROUP_CALL_SHARE_MEM_ROOT_PASS_STANDALONE == rootPass
                && infoList[i].type <= FCMS_GROUP_CALL_TYPE_ROOM)
            {
                continue;
            }

            if (FALSE == fcmsGroupCallShareMemRowShouldWrite(&infoList[i], deviceArea))
            {
                continue;
            }

            parentIndex = writeCount;
            childCount = 0;
            fcmsGroupCallShareMemInfoFill(&shareInfo[writeCount], &infoList[i], 0, callMode);
            writtenFlag[i] = TRUE;
            writeCount++;

            for (j = 0; j < dbSize; j++)
            {
                if (TRUE == writtenFlag[j]
                    || infoList[j].source != infoList[i].source
                    || 0 == strlen(infoList[j].parentRule)
                    || 0 != strcmp(infoList[j].parentRule, infoList[i].rule))
                {
                    continue;
                }

                if (FALSE == fcmsGroupCallShareMemRowShouldWrite(&infoList[j], deviceArea))
                {
                    continue;
                }

                {
                    int32_t k = 0;
                    int32_t roomShareIndex = 0;
                    int32_t grandChildLogical = 0;

                    roomShareIndex = writeCount;
                    fcmsGroupCallShareMemInfoFill(&shareInfo[writeCount], &infoList[j], 0, callMode);
                    writtenFlag[j] = TRUE;
                    writeCount++;

                    if (FCMS_GROUP_CALL_TYPE_ROOM == infoList[j].type)
                    {
                        for (k = 0; k < dbSize; k++)
                        {
                            if (TRUE == writtenFlag[k]
                                || infoList[k].source != infoList[i].source
                                || 0 == strlen(infoList[k].parentRule)
                                || 0 != strcmp(infoList[k].parentRule, infoList[j].rule)
                                || infoList[k].type <= FCMS_GROUP_CALL_TYPE_ROOM)
                            {
                                continue;
                            }

                            grandChildLogical++;

                            if (FALSE == fcmsGroupCallShareMemRowShouldWrite(&infoList[k], deviceArea))
                            {
                                continue;
                            }

                            fcmsGroupCallShareMemInfoFill(&shareInfo[writeCount], &infoList[k], 0, callMode);
                            writtenFlag[k] = TRUE;
                            writeCount++;
                        }

                        /* 逻辑子设备数(展示/统计)，可与实际写入共享内存的子行数不一致 */
                        shareInfo[roomShareIndex].childCount = grandChildLogical;
                    }

                    childCount++;
                }
            }

            shareInfo[parentIndex].childCount = childCount;
        }
    }

    for (i = 0; i < dbSize; i++)
    {
        if (TRUE == writtenFlag[i])
        {
            continue;
        }

        if (FALSE == fcmsGroupCallShareMemRowShouldWrite(&infoList[i], deviceArea))
        {
            continue;
        }

        fcmsGroupCallShareMemInfoFill(&shareInfo[writeCount], &infoList[i], 0, callMode);
        writtenFlag[i] = TRUE;
        writeCount++;
    }

    header->total = writeCount;
    if (0 != msync(mapAddr, mapSize, MS_SYNC))
    {
        logError(gFcmsGroupCallLog, "%s: msync[%s] failed. errno[%d]",
                 __FUNCTION__, FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH, errno);
    }

cleanup:
    if (NULL != mapAddr)
    {
        munmap(mapAddr, mapSize);
    }
    if (fd >= 0)
    {
        close(fd);
    }
    free(infoList);
    free(writtenFlag);

    logInfo(gFcmsGroupCallLog, "%s: totalCost=%lldms prepToFilterCost=%lldms",
            __FUNCTION__, fcmsGroupCallTimeMsGet() - totalStartMs, prepToFilterCostMs);

    (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);
    return status;
}

/* 判断条目是否为挂在于父规则下的子类型（室内机/门禁/应用联系人） */
bool_t fcmsGroupCallDbInfoIsChildType(fcmsGroupCallEntry_t *info)
{
    if (NULL == info)
    {
        return FALSE;
    }

    return (FCMS_GROUP_CALL_TYPE_INDOOR == info->type
        || FCMS_GROUP_CALL_TYPE_ACCESS == info->type
        || FCMS_GROUP_CALL_TYPE_CONTACT == info->type
        || FCMS_GROUP_CALL_TYPE_PHONE_APP == info->type) ? TRUE : FALSE;
}
status_t fcmsPnpGroupCallDialByRoomRule(const char *roomRule)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    int32_t j = 0;
    fcmsGroupCallEntry_t room = {0};
    fcmsGroupCallEntry_t row = {0};
    bool_t roomFound = FALSE;
    int32_t childCount = 0;
    int32_t groupId = 0;
    cfmDialedNumInfo_t numInfo = {0};
    int32_t *chans = NULL;
    int32_t successCount = 0;
    int32_t chan = 0;
    status_t stepRet = OK;
    const char *dialNumber = NULL;
    const char *childParentRule = NULL;
    pnpMqttCallMode_e callMode = PNP_MQTT_CALL_MODE_LOCAL;
    fcmsGroupCallDialTarget_e dialTarget = FCMS_GROUP_CALL_DIAL_TARGET_IP;

    logInfo(gFcmsGroupCallLog, "%s: enter roomRule=%s", __FUNCTION__,
            (NULL != roomRule) ? roomRule : "(null)");

    if (NULL == roomRule || '\0' == roomRule[0])
    {
        logError(gFcmsGroupCallLog, "%s: invalid roomRule", __FUNCTION__);
        return ERROR;
    }

    dbSize = fcmsGroupCallDbListTotalGet();
    logInfo(gFcmsGroupCallLog, "%s: dbSize=%d", __FUNCTION__, (int)dbSize);
    if (dbSize <= 0)
    {
        logError(gFcmsGroupCallLog, "%s: empty group call db", __FUNCTION__);
        return ERROR;
    }

    for (i = 0; i < dbSize; i++)
    {
        memset(&row, 0, sizeof(row));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &row))
        {
            continue;
        }
        if (FCMS_GROUP_CALL_TYPE_ROOM != row.type)
        {
            continue;
        }
        if (0 != strcmp(row.rule, roomRule) && 0 != strcmp(row.name, roomRule))
        {
            continue;
        }
        room = row;
        roomFound = TRUE;
        logInfo(gFcmsGroupCallLog,
                "%s: room found rule=%s name=%s parentRule=%s type=%d source=%d sipLine=%d",
                __FUNCTION__, room.rule, room.name, room.parentRule, (int)room.type, (int)room.source,
                (int)room.sipLine);
        break;
    }

    if (FALSE == roomFound)
    {
        logError(gFcmsGroupCallLog, "%s: room rule[%s] not found", __FUNCTION__, roomRule);
        return ERROR;
    }

    callMode = fcmsPnpCallModeGet();
    dialTarget = fcmsGroupCallRoomDialTargetGet(&room, callMode);
    childParentRule = ('\0' != room.rule[0]) ? room.rule : roomRule;
    logInfo(gFcmsGroupCallLog, "%s: dialTarget=%d callMode=%d childParentRule=%s", __FUNCTION__,
            (int)dialTarget, (int)callMode, (NULL != childParentRule) ? childParentRule : "(null)");

    if (FCMS_GROUP_CALL_DIAL_TARGET_RULE == dialTarget)
    {
        memset(&numInfo, 0, sizeof(numInfo));
        if (OK != cfmNumInfoInitByDefault(&numInfo))
        {
            logError(gFcmsGroupCallLog, "%s: cfmNumInfoInitByDefault failed roomRule[%s]", __FUNCTION__,
                     room.rule);
            return ERROR;
        }

        uStrSafeCopy(numInfo.dialedNumber, (int32_t)sizeof(numInfo.dialedNumber), room.rule);
        numInfo.cursor = (int32_t)strlen(numInfo.dialedNumber);
        numInfo.line = room.sipLine;
        numInfo.mediaType = CALL_MEDIA_TYPE_DEFAULT;
        numInfo.featureType = CALL_FEATURE_TYPE_NORMAL;
        numInfo.dialSubState = NEW_DIAL;

        chan = makeCall(&numInfo);
        if (chan < 0)
        {
            logError(gFcmsGroupCallLog, "%s: makeCall room rule[%s] failed line[%d] ret=%d", __FUNCTION__,
                     room.rule, (int)room.sipLine, (int)chan);
            return ERROR;
        }

        logInfo(gFcmsGroupCallLog, "%s: makeCall room rule[%s] ok chan=%d", __FUNCTION__, room.rule, (int)chan);
        return OK;
    }

    childCount = 0;
    for (i = 0; i < dbSize; i++)
    {
        memset(&row, 0, sizeof(row));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &row))
        {
            continue;
        }
        if (0 != strcmp(row.parentRule, childParentRule))
        {
            continue;
        }
        if (FALSE == fcmsGroupCallDbInfoIsChildType(&row))
        {
            continue;
        }
        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(&row, dialTarget);
        if (NULL == dialNumber || '\0' == dialNumber[0])
        {
            continue;
        }
        childCount++;
        logInfo(gFcmsGroupCallLog,
                "%s: child[%d] rule=%s dialNumber=%s name=%s parentRule=%s type=%d sipLine=%d dialTarget=%d",
                __FUNCTION__, (int)childCount, row.rule, dialNumber, row.name, row.parentRule, (int)row.type,
                (int)row.sipLine, (int)dialTarget);
    }

    logInfo(gFcmsGroupCallLog, "%s: childCount=%d", __FUNCTION__, (int)childCount);
    if (childCount <= 0)
    {
        logError(gFcmsGroupCallLog, "%s: room[%s] has no dialable children for target[%d]", __FUNCTION__,
                 roomRule, (int)dialTarget);
        return ERROR;
    }

    chans = (int32_t *)malloc(sizeof(int32_t) * (size_t)childCount);
    if (NULL == chans)
    {
        logError(gFcmsGroupCallLog, "%s: malloc chans failed size=%d", __FUNCTION__, (int)childCount);
        return ERROR;
    }

    groupId = cfmGroupCallIdCreate();
    logInfo(gFcmsGroupCallLog, "%s: cfmGroupCallIdCreate groupId=%d", __FUNCTION__, (int)groupId);
    if (groupId <= 0)
    {
        logError(gFcmsGroupCallLog, "%s: cfmGroupCallIdCreate failed id=%d", __FUNCTION__, (int)groupId);
        free(chans);
        return ERROR;
    }

    successCount = 0;
    for (i = 0; i < dbSize; i++)
    {
        memset(&row, 0, sizeof(row));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &row))
        {
            continue;
        }
        if (0 != strcmp(row.parentRule, childParentRule))
        {
            continue;
        }
        if (FALSE == fcmsGroupCallDbInfoIsChildType(&row))
        {
            continue;
        }
        dialNumber = fcmsGroupCallEntryDialNumberGetByTarget(&row, dialTarget);
        if (NULL == dialNumber || '\0' == dialNumber[0])
        {
            continue;
        }

        memset(&numInfo, 0, sizeof(numInfo));
        if (OK != cfmNumInfoInitByDefault(&numInfo))
        {
            logError(gFcmsGroupCallLog, "%s: cfmNumInfoInitByDefault failed number[%s]", __FUNCTION__,
                     dialNumber);
            stepRet = ERROR;
            break;
        }

        uStrSafeCopy(numInfo.dialedNumber, (int32_t)sizeof(numInfo.dialedNumber), dialNumber);
        numInfo.cursor = (int32_t)strlen(numInfo.dialedNumber);
        numInfo.line = row.sipLine;
        numInfo.groupCallId = groupId;
        numInfo.mediaType = CALL_MEDIA_TYPE_DEFAULT;
        numInfo.featureType = CALL_FEATURE_TYPE_NORMAL;
        numInfo.dialSubState = NEW_DIAL;

        logInfo(gFcmsGroupCallLog,
                "%s: makeCall dialedNumber=%s cursor=%d line=%d groupCallId=%d mediaType=%d featureType=%d dialSubState=%d",
                __FUNCTION__, numInfo.dialedNumber, (int)numInfo.cursor, (int)numInfo.line,
                (int)numInfo.groupCallId, (int)numInfo.mediaType, (int)numInfo.featureType,
                (int)numInfo.dialSubState);

        chan = makeCall(&numInfo);
        if (chan < 0)
        {
            logError(gFcmsGroupCallLog, "%s: makeCall failed number[%s] line[%d] ret=%d", __FUNCTION__,
                     dialNumber, (int)row.sipLine, (int)chan);
            stepRet = ERROR;
            break;
        }
        logInfo(gFcmsGroupCallLog, "%s: makeCall ok number[%s] chan=%d", __FUNCTION__, dialNumber, (int)chan);
        chans[successCount] = chan;
        successCount++;
    }

    if (OK != stepRet)
    {
        logInfo(gFcmsGroupCallLog, "%s: rollback closing %d call(s)", __FUNCTION__, (int)successCount);
        for (j = 0; j < successCount; j++)
        {
            logInfo(gFcmsGroupCallLog, "%s: closeCall chan=%d", __FUNCTION__, (int)chans[j]);
            (void)closeCall(chans[j]);
        }
        free(chans);
        logError(gFcmsGroupCallLog, "%s: exit ERROR", __FUNCTION__);
        return ERROR;
    }

    free(chans);
    logInfo(gFcmsGroupCallLog, "%s: exit OK dialed %d leg(s)", __FUNCTION__, (int)successCount);
    return OK;
}

/* 模块初始化：互斥锁、配置监听与首次 DB 同步 */
status_t fcmsGroupCallInit(void)
{
    if (OK != fcmsGroupCallDataMutexInit())
    {
        logError(gFcmsGroupCallLog, "%s: mutex init failed.", __FUNCTION__);
        return ERROR;
    }

    if (OK != fcmsGroupCallDbSync())
    {
        logError(gFcmsGroupCallLog, "%s: init sync db failed.", __FUNCTION__);
    }
    logDebug(gFcmsGroupCallLog, "%s", __FUNCTION__);
    return OK;
}

/* 模块反初始化：注销配置回调并销毁互斥锁 */
status_t fcmsGroupCallUninit(void)
{
    fcmsGroupCallDataMutexDestroy();
    logDebug(gFcmsGroupCallLog, "%s", __FUNCTION__);
    return OK;
}
