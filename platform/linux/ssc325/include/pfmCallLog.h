/**
 *@file pfmCallLog.h
 *@brief callLog通用API
 *@author summer
 *@date 2015-10-10
 */
 
#ifndef _PFM_CALLLOG_H_
#define _PFM_CALLLOG_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "pfmApi.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C" {
#endif

#define PFM_EVENT_NEW_CALL_LOG  "PFM_EVENT_NEW_CALL_LOG"


#define MAX_CALLLOGS_ITEM_LEN (E164_LEN_MAX)
#define MAX_CALLLOGS_NAME_LEN 64
#define DB_CALLLOG_TABLE_NAME_STR SDEV_TAB_LOCAL_CALLLOG_NAME
#define CALLLOG_COLUMN_NUM  18
#define MAX_CALLLOGS_SEARCH_NUM 100     /*每次查询通话记录的最大数量*/

#define CALLLOG_INT_ID "ID"
#define CALLLOG_CHAR_CONTACTNAME "contactname"
#define CALLLOG_CHAR_NUMBER "number"
#define CALLLOG_CHAR_DISPLAY "display"
#define CALLLOG_INT_TIME "time"
#define CALLLOG_INT_DUR "dur"
#define CALLLOG_INT_TYPE "type"
#define CALLLOG_INT_FLAG "flag"
#define CALLLOG_INT_LINE "line"
#define CALLLOG_INT_MEDIATYPE "mediaType"
#define CALLLOG_INT_CONTACTSOURCE "contactSource"
#define CALLLOG_INT_ENDREASON "endReason"
#define CALLLOG_INT_NUMBERTYPE "numberType"
#define CALLLOG_INT_ALIAS "alias"
#define CALLLOG_CHAR_LINE_URI   "lineUri"   /* 线路的uri; 例如: 123@SIP3 */
#define CALLLOG_CHAR_ENCRYPTEDNUMBER  "encryptedNumber"
#define CALLLOG_CHAR_IMAGEID "imageId"
#define CALLLOG_CHAR_CAPTUREFILEPATH "captureFilePath"

typedef enum
{
    GET_ALL_CALLLOG,                    /* 所有通话记录  */
    GET_ALL_CALLLOG_IN,                 /* 打入电话的总数目  */
    GET_ALL_CALLLOG_OUT,                /* 打出电话的总数目  */
    GET_ALL_MISS_CALL,
    GET_ALL_FORWARD_CALL,
    GET_ALL_MISS_CALL_UNREAD
}callLogSearchType_e;

typedef enum
{
    CALLLOG_IN = 0,
    CALLLOG_OUT = 1,
    CALLLOG_MISSED = 2,
    CALLLOG_FORWARD = 3,
}pfmCallLogType_e;

typedef enum
{
    CALLLOG_READED = 0,  /*已查看*/
    CALLLOG_UNREAD = 1   /*未查看*/
}pfmCallLogInUnreadType_e;

typedef enum{
    TBL_CALLLOG_ID,
    TBL_CALLLOG_CONTACTNAME,
    TBL_CALLLOG_NUMBER,
    TBL_CALLLOG_DISPLAY,
    TBL_CALLLOG_TIME,
    TBL_CALLLOG_DUR, 
    TBL_CALLLOG_TYPE,
    TBL_CALLLOG_FLAG,
    TBL_CALLLOG_LINE,
    TBL_CALLLOG_MEDIATYPE
}eCallLogCol_e;

/**
 * @brief 记录通话结束的原因
 */
typedef enum
{
    CALL_END_NORMAL = 0,  /*正常结束通话*/
    CALL_END_USER_REJECT, /*用户按拒接键*/
    CALL_END_DND,         /*开启了DND*/
    CALL_END_BLACKLIST,   /*在黑名单中*/
    CALL_END_PORT_BUSY,   /*port busy*/
    CALL_END_MEDIA_ERROR, /*媒体协商出错*/
    
}pfmCallEndReason_e;

typedef struct{
    int32_t id; /**the id that specified in callLog table*/
    int32_t contactSource;  /*联系人名字的来源，0:number 1:callLog, 2:sip, 3:ldap, 4:local*/
    char contactName[MAX_CALLLOGS_NAME_LEN]; /**the contact name exist if the callLog number is in contact table, else this val is 0*/
    char number[MAX_CALLLOGS_ITEM_LEN];
    char display[MAX_CALLLOGS_NAME_LEN];
    char encryptedNumber[MAX_CALLLOGS_ITEM_LEN];
    uint32_t time; /**If you want, time could be use unsigned int to store*/
    uint32_t dur; /**通话时长，dur != 0,表示已接，dur=0，表示未接*/
    pfmCallLogType_e type; /**IN(type = 0) or OUT(type = 1)*/
    pfmCallLogInUnreadType_e flag; /**未接来电是否已查看，已查看(flag = 0)，未查看(flag = 1)*/
    int32_t line;
    int32_t mediaType;  /**用于区分视频和语音通话的类型*/
    pfmCallEndReason_e reason;  /*通话结束的原因*/
    int32_t numberType;
    char alias[MAX_CALLLOGS_NAME_LEN];
    char imageId[MAX_CALLLOGS_NAME_LEN];
    char thirdPartyNumber[E164_LEN_MAX]; /*前转时上报event的消息，产品不需要关心*/
    char lineUri[LINE_URI_LEN];     /* 通话所用线路的uri; 格式: lineNumber@SIPN */
    char captureFilePath[FILE_PATH_LEN_MAX];   /* 保存抓拍数据的地址 */    
}pfmCallLogInfo_t;

typedef enum
{
    CALLLOG_SEARCH_INVALID = 0,
    CALLLOG_SEARCH_CONTACTNAME_EQUAL,                   /*1 select * from callLogs where contactName = '';*/
    CALLLOG_SEARCH_CONTACTNAME_LIKE,                    /*2 select * from callLogs where contactName like '所要查%';*/
    CALLLOG_SEARCH_CONTACTNAME_END_LIKE,                /*3 select * from callLogs where contactName like '%所要查';*/
    CALLLOG_SEARCH_NUMBER_EQUAL,                        /*4 select * from callLogs where number = '';*/
    CALLLOG_SEARCH_NUMBER_LIKE,                         /*5 select * from callLogs where number like '所要查%';*/
    CALLLOG_SEARCH_NUMBER_END_LIKE,                     /*6 select * from callLogs where number like '%所要查';*/
    CALLLOG_SEARCH_RECIVED_CALL,       /*根据已接             7 select * from callLogs where dur > 0;*/
    CALLLOG_SEARCH_RECIVED_CALL_CONTACTNAME_EQUAL,      /*8 select * from  callLogs where dur > 0 and contactName = '';*/
    CALLLOG_SEARCH_RECIVED_CALL_CONTACTNAME_LIKE,       /*9 select * from callLogs where dur > 0 and contactName like '所要查%';*/
    CALLLOG_SEARCH_RECIVED_CALL_CONTACTNAME_END_LIKE,    /*10 select * from callLogs where dur > 0 and contactName like '%所要查';*/
    CALLLOG_SEARCH_RECIVED_CALL_NUMBER_EQUAL,           /*11 select * from callLogs where dur > 0 and number = '';*/
    CALLLOG_SEARCH_RECIVED_CALL_NUMBER_LIKE,            /*12 select * from callLogs where dur > 0 and number like '所要查%';*/
    CALLLOG_SEARCH_RECIVED_CALL_NUMBER_END_LIKE,        /*13 select * from callLogs where dur > 0 and number like '%所要查';*/
    CALLLOG_SEARCH_MISSING_CALL,      /*根据未接              14 select * from callLogs where type = 2;*/
    CALLLOG_SEARCH_MISSING_CALL_CONTACTNAME_EQUAL,      /*15 select * from  callLogs where type = 2 and contactName = '';*/
    CALLLOG_SEARCH_MISSING_CALL_CONTACTNAME_LIKE,       /*16 select * from callLogs where type = 2 and contactName like '所要查%';*/
    CALLLOG_SEARCH_MISSING_CALL_CONTACTNAME_END_LIKE,    /*17 select * from callLogs where type = 2 and contactName like '%所要查';*/
    CALLLOG_SEARCH_MISSING_CALL_NUMBER_EQUAL,           /*18 select * from callLogs where type = 2 and number = '';*/
    CALLLOG_SEARCH_MISSING_CALL_NUMBER_LIKE,            /*19 select * from callLogs where type = 2 and number like '所要查%'*/
    CALLLOG_SEARCH_MISSING_CALL_NUMBER_END_LIKE,        /*20 select * from callLogs where type = 2 and number like '%所要查';*/
    CALLLOG_SEARCH_IN,                /*根据打入              21 select * from callLogs where type = 0 ;*/
    CALLLOG_SEARCH_IN_CALL_CONTACTNAME_EQUAL,           /*22 select * from callLogs where type = 0 and contactName = '';*/
    CALLLOG_SEARCH_IN_CALL_CONTACTNAME_LIKE,            /*23 select * from callLogs where type = 0 and contactName like '所要查%';*/
    CALLLOG_SEARCH_IN_CALL_CONTACTNAME_END_LIKE,         /*24 select * from callLogs were type = 0 and contactName like '%所要查';*/
    CALLLOG_SEARCH_IN_CALL_NUMBER_EQUAL,                /*25 select * from callLogs where type = 0 and number = '';*/
    CALLLOG_SEARCH_IN_CALL_NUMBER_LIKE,                 /*26 select * from callLogs where type = 0 and number like '所要查%';*/
    CALLLOG_SEARCH_IN_CALL_NUMBER_END_LIKE,             /*27 select * from callLogs where type = 0 and number like '%所要查';*/
    CALLLOG_SEARCH_OUT,               /*根据打出              28 select * from callLogs where type = 1 ;*/
    CALLLOG_SEARCH_OUT_CALL_CONTACTNAME_EQUAL,          /*29 select * from callLogs where type = 1 and contactName = '';*/
    CALLLOG_SEARCH_OUT_CALL_CONTACTNAME_LIKE,           /*30 select * from callLogs where type = 1 and contactName like '所要查%';*/
    CALLLOG_SEARCH_OUT_CALL_CONTACTNAME_END_LIKE,        /*31 select * from callLogs where type = 1 and contactName like '%所要查';*/
    CALLLOG_SEARCH_OUT_CALL_NUMBER_EQUAL,               /*32 select * from callLogs where type = 1 and number = '';*/
    CALLLOG_SEARCH_OUT_CALL_NUMBER_LIKE,                /*33 select * from callLogs where type = 1 and number like '所要查%';*/
    CALLLOG_SEARCH_OUT_CALL_NUMBER_END_LIKE,            /*34 select * from callLogs where type = 1 and number like '%所要查';*/
    CALLLOG_SEARCH_END_USER_REJECT,  /*通话为用户挂断            35 select * from callLogs where EndReason = 1;*/
    CALLLOG_SEARCH_END_DND,     /*通话为DND拦截                36 select * from callLogs where EndReason = 2;*/
    CALLLOG_SEARCH_END_BLACKLIST,   /*号码在黑名单              37 select * from callLogs where EndReason = 3;*/
    CALLLOG_SEARCH_MISSING_CALL_CONTACTNAME_OR_NUMBER,   /*38 select * from callLogs where (contactName like '所要查%' or number like '所要查%' )and type = 2*/
    CALLLOG_SEARCH_IN_CALL_CONTACTNAME_OR_NUMBER,       /*39 select * from callLogs where (contactName like '所要查%' or number like '所要查%' )and type = 0*/
    CALLLOG_SEARCH_OUT_CALL_CONTACTNAME_OR_NUMBER,       /*40 select * from callLogs where (contactName like '所要查%' or number like '所要查%' )and type = 1*/
    CALLLOG_SEARCH_CONTACT_NUMBER,                       /*41 select * from callLogs where (contactName like '所要查%' or number like '所要查%'*/
    CALLLOG_SEARCH_FORWARD_CALL_CONTACTNAME_OR_NUMBER,   /*42 select * from callLogs where (contactName like '所要查%' or number like '所要查%' )and type = 3*/
    CALLLOG_SEARCH_IMAGEID_EQUAL,                        /*43 select * from callLogs where imageId = '';*/
}callLogSearchTypes_e;

typedef enum
{
    CALLLOG_SORT_INVALID = 0,
    CALLLOG_SORT_CONTACTNAME_ASC, //按用户名升序
    CALLLOG_SORT_CONTACTNAME_DESC,//按用户名降序
    CALLLOG_SORT_NUMBER_ASC,  //按电话号码升序
    CALLLOG_SORT_NUMBER_DESC, //按电话号码降序
    CALLLOG_SORT_TIME_ASC,  //按时间升序
    CALLLOG_SORT_TIME_DESC,  //按时间降序
}callLogSearchSort_e;

typedef enum
{
    CACHE_LAST_OUT_CALLLOG,
    CACHE_LAST_MISSED_CALLLOG,
    CACHE_CALLLOG_TYPE_MAX,
}pfmCallLogCacheType_e;

typedef struct
{
    callLogSearchTypes_e curType; /*<当前搜索的类型，全局/号码/名称/别名/已接未接/来电时间等 */
    callLogSearchSort_e curSort; /*<当前搜索的排序规则，按何类型升序降序 */
    char filterStr[MAX_CALLLOGS_NAME_LEN];  /**<当前搜索的 */
}callLogSearchInfo_t;


/**Callact API*/
/**
 *@brief get the num of all the callLogs.
 */
 int32_t getCallLogNum();

/**
 * @brief get the num of all the callLogs.
 * @param pb 网络calllog描述符，本地电话本传NULL
 * @param param 网络calllog传url，本地电话本传NULL
 */
int32_t getNetCallLogNum(sDB *pb, const char *param);

/**
*@brief 获取数据库中指定类型和指定行数的信息
*@param rowIndex 指定第几行
*@param searchType 通话记录类型
*@param sort search结果排序
*@param sortByColumn 当排序类型有效时，必须在此指定有效的列名，结果会按此列的升序/降序排列
*@param info 存储获取的信息
*@return OK/ERROR
*/
status_t getCallLogInfoByIndexWithSearchInfo(int32_t rowIndex, callLogSearchType_e searchType, searchSort_e sort, char *sortByColumn, pfmCallLogInfo_t *info);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getCallLogInfoByIndex(int32_t rowIndex, pfmCallLogInfo_t *info); 

/**
 *@brief get the callLog info
 *@param info – the info we will store.
 *@param queryType – the query type, for example: time desc or asc
 */
status_t getCallLogInfo(int32_t id, pfmCallLogInfo_t *info);

/**
 * @brief get the callLog info
 * @param id -  the id of callLog we want to query
 * @param info – the info we will store. 
 * @param pb 网络calllog描述符，本地电话本传NULL
 * @param param - 本地传NULL
 * @return OK/ERROR
 */
status_t getNetCallLogInfo(int32_t id, pfmCallLogInfo_t *info, sDB *pb, const char *param);

/**
 *@brief update the callLog info into callLog table. This function mainly used to modify the dur in out call mode.
 *@param info – the content of the callLog, it should include the correct callLog id.
 */
status_t setCallLogInfo(pfmCallLogInfo_t *info);

/**
 *@brief delete the specified callLog.
 *@param id – the callLog id in callLog table.
 */
status_t delCallLog(int32_t id);

status_t delNetCallLog(sDB *pb, int32_t id, const char *param);

status_t pfmCallLogFullDeleteCheck();

/**
 *@brief delete all the callLog in table.
 */
status_t delAllCallLog();

status_t delAllNetCallLog(sDB *pb, const char *param);



/**
 *@brief add a callLog to callLog table.
 *@param info – the callLog info. Note: the id in info should be zero. If callLog added successful, the id should be write into info.
 */
status_t addCallLog(pfmCallLogInfo_t *info);

/**
 * @brief callLog查询之后更新contactName,因为数据库保存的contactName比较旧，
 * 因此在查询完callLog的信息进行显示时需要更新一下contactName。
 * 为了callLog显示的名字与通话时显示的名字一致，只更新来源为本地的contactName
 * @param logInfo 要更新的calllog
 * @return OK/ERROR
 */
status_t getContactNameByCallLogNumber(pfmCallLogInfo_t *logInfo);

/**
 *@brief search callLog by telnumber.
 *@param tel - 指定的telnumber
 *@param line 要查询的线路
 *@param 储存callLogId的结构体指针
 *@return OK/ERROR
 */
status_t getCallLogIdByTelNumber(const char *tel, int32_t line, tIdList *idList);

/**
 * @brief 根据号码和线路查询通话记录中保存的联系人的名字
 * @param number 要查询的号码
 * @param line 要查询的线路
 * @param contactName 保存查到的名字
 * @param nameLen name的长度，防止越界
 * @param imageId 头像唯一标识
 * @param imageIdLen imageId的长度，防止越界
 * @return 成功返回OK，否则返回ERROR
 */
status_t pfmGetCallLogNameAndImageByNumber(char *number, int32_t line, char *name, int32_t nameLen, char *imageId, int32_t imageIdLen);

/**
 *@brief 按类型搜索打入,打出,已接,未接...电话的总数目
 *@param type 要搜索的类型 :打入,打出...
 *@param idList 回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 通话总数
 */
int32_t getCallLogIdBySearchType(callLogSearchType_e searchType,tIdList *idList);

/**
 *@brief 按类型搜索打入,打出,已接,未接...电话的总数目，调用者需要用pfmFreeSearchResult释放内存
 *@param type 要搜索的类型 :打入,打出...
 *@param searchResult 回填搜索到的信息
 *@return OK/ERROR
 */
pfmSearchResult_t *getCallLogInfoBySearchType(callLogSearchType_e searchType);


/**
 *@brief 搜索最后一条的Info
 *@param searchType 要搜索的类型 :已接(2)  未接(3)    打出(6)
 *@return 返回搜索到的最后一条的Info需要调用者手动释放
 */
pfmCallLogInfo_t *getCallLogLastInfo(callLogSearchType_e searchType);


void pfmCallLogInformMissedCall();

void pfmCallLogInformFowarded(char *forwardTo);
/**
 *@brief 通过号码和线路异步查询通话记录中保存的联系人的名字并调用回调函数设置联系人信息
 *@param telNumber 号码
 *@param line 线路
 *@param noticeContactInfo 回调函数
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t pfmUpdateContactInfoByNumberFromCalllog(char *telNumber, int32_t line, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);


/**
 *@brief 系统启动时初始化数据表
 */
void pfmCallLogModuleInit();

/**
 * @brief pfm callLog 子模块取消初始化
 */
void pfmCallLogModuleUnInit();

/**
 *@brief callLog查询接口
 *@param info 要查询类型，排序规则
 *@param pb 网络calllog描述符，本地callLog传NULL
 *@param param 网络calllog传url，本地callLog传NULL
 *@return 返回搜索到的Info需要调用者手动释放
 */
pfmSearchResult_t *callLogSearch(callLogSearchInfo_t *info,sDB *pb, const char *param);

/**
 *@brief 分页搜索通话记录
 *@param searchType 通话记录类型
 *@param page 从第几页开始返回结果, 从1开始
 *@param pagecount 表示的是一页的最大个数.小于等于0查全部联系人
 *@param targetColumn search结果为此列的值
 *@param sort 查询结果排序方式
 *@param sortByColumn 查询结果排序的依据
 *return 成功返回结果，需要用pfmFreeSearchResult函数释放内存。失败返回NULL
 */
pfmSearchResult_t *getCallLogInfoByPage(callLogSearchType_e searchType, int32_t page, int32_t pagecount, char *targetColumn, searchSort_e sort, char *sortByColumn);

/**
 *@brief 获取redial时的信息
 *@param callLog 要更新的calllog,为NULL时会清空redial信息结构体
 *return 无
 */
void pfmRedialInfoUpdate(pfmCallLogInfo_t *callLog);

/**
 *@brief 获取redial时的信息
 *return 成功redial信息结构体，需要调用者手动释放内存，失败返回NULL
 */
pfmCallLogInfo_t *pfmRedialInfoGet();

/**
 *@brief 更新缓存的callLog信息
 *@param type 需要更新缓存的callLog类型
 *@param callLog 要更新的calllog,为NULL时会清空redial信息结构体
 *return 无
 */
void pfmCacheCallInfoUpdate(pfmCallLogCacheType_e type, pfmCallLogInfo_t *callLog);

/**
 *@brief 获取回拨时的信息
 *return 获取到的回拨信息结构体，需要调用者手动释放内存，失败返回NULL
 */
pfmCallLogInfo_t *pfmCallBackInfoGet();

/**
 *@brief 获取指定联系人的所有通话记录
 *@param contactInfo 联系人信息结构体指针
 *return 查询结果的id list,用后需要使用pfmFreeCallLogIdList释放
 */
//ulist_t *pfmGetAllCalllogInfoByContactInfo(contactInfo_t *contactInfo);

/**
 *@brief 释放pfmGetAllCalllogInfoByContactInfo获取的list
 *@callLogIdList id list
 */
void pfmFreeCallLogIdList(ulist_t *callLogIdList);

status_t delSelectCalllogImage(char *selectItem);

#ifdef __cplusplus
}
#endif

#endif /* _CALLLOG_H_ */
