/**
 *@file pfmSms.h
 *@brief sms通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_SMS_H_
#define _PFM_SMS_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "pfmApi.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define MAX_SMS_ITEM_LEN (E164_LEN_MAX)
#define MAX_SMS_ITEM_MSG_LEN (512)
#define MAX_SMSS_ITEM_LEN  (E164_LEN_MAX)

#define DB_SMS_TABLE_NAME_STR SDEV_TAB_LOCAL_SMS_NAME
#define SMS_COLUMN_NUM 9

#define SMS_INT_ID "ID"
#define SMS_CHAR_CONTACTNAME "contactName"
#define SMS_CHAR_NUMBER "number"
#define SMS_INT_TIME "time"
#define SMS_CHAR_MSG "msg"
#define SMS_INT_TYPE "type"
#define SMS_INT_FLAG "flag"
#define SMS_INT_LINE "line"

typedef enum
{
    SMS_SEND = 0,            /* 发送*/
    SMS_RECEIVED = 1,        /* 接收*/
    SMS_DRAFT = 2,           /* 草稿*/
    SMS_SEND_FAILED = 3,     /* 发送失败*/
}pfmSmsType_e;

typedef enum
{
    PFM_STATE_INVALID = -1,
    SEND_SUCCESS_OR_READED = 0,
    SEND_FAILED_OR_UNREAD = 1,
    PFM_MSG_SENDING = 2,
    
}pfmSmsFlag_e;

typedef struct
{
    int32_t id; /*the id that specified in Sms table*/
    char contactName[MAX_SMS_ITEM_LEN]; /*the contact name exist if the Sms number is in contact table, else this val is 0*/
    char number[MAX_SMS_ITEM_LEN];
    uint32_t time; /*If you want, time could be use unsigned int to store*/
    char msg[MAX_SMS_ITEM_MSG_LEN];
    pfmSmsType_e type;/* send = 0 or received = 1*/ 
    pfmSmsFlag_e flag; /*Judgment on type send (success = 0,or failed = 1),received(readed = 0,or unread = 1)*/
    int32_t line;
    char msgId[MAX_SMS_ITEM_LEN];
}smsInfo_t;

typedef enum
{
    SMS_SEARCH_ALL, /* search id of all the sms*/
    SMS_SEARCH_NUMBER, /* search号码，模糊查询，结果为id */
    SMS_SEARCH_TIME, /* search sms time，模糊查询，结果为id */
    SMS_SEARCH_LINE, /* search sms line，模糊查询，结果为id */
    SMS_SEARCH_SEND_ALL, /* search sms type = 0*/
    SMS_SEARCH_SEND_SUCCESS, /* search sms type = 0,and flag = 0*/
    SMS_SEARCH_SEND_FAILED, /* search sms type = 0,and flag = 1*/
    SMS_SEARCH_SENDING, /* search sms type = 0,and flag = 2*/
    SMS_SEARCH_RECEIVED_ALL, /* search sms type = 1*/
    SMS_SEARCH_RECEIVED_READED, /* search sms type = 1, and flag = 0*/
    SMS_SEARCH_RECEIVED_UNREAD, /* search sms type = 1, and flag = 1*/
    SMS_SEARCH_DRAFT,  /*获取草稿箱中的消息*/
}smsSearchType_e;

typedef struct
{
    smsSearchType_e curType; /**< 当前搜索短消息的类型，全局/号码/已读/未读 等 */
    char filterStr[MAX_SMSS_ITEM_LEN]; /**< 当前搜索短消息的... */
}smsSearchInfo_t;

typedef int32_t (*pfmSmsRecvFunc)(int32_t line, char *number, char *name, char *message);

/**
 *@brief 快速获取短消息的数据,调用者需要用pfmFreeSearchResult释放内存
 *@param info 要查询的信息，调用者自己构建的查询字段
 *@return 查询到的结果，需要调用者自己去解析
 */
pfmSearchResult_t *pfmSmsSearch(smsSearchInfo_t *info);

/*Sms API*/
/**
 *@brief get the num of all the calllogs.
 */
int32_t getSmsNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getSmsInfoByIndex(int32_t rowIndex, smsInfo_t *info);

/**
 *@brief get the msg info
 *@param index—the index of msg we want to query
 *@param info – the info we will store.
 *@param queryType – the query type, for example: by number, by line, etc…
 */
status_t getSmsInfo(int32_t id, smsInfo_t *info);

/**
 *@brief delete the specified msg.
 *@param id – the msg id in msg table.
 */
status_t delSms(int32_t id);

/**
 *@brief delete the msg in type.
 *@param type 删除所有发送的消息 or 删除所有接收的消息
 */
status_t delSmsByType(pfmSmsType_e type);

/**
 *@brief 检查 SMS Save Enable配置项，若配置项为disable，需要删除其它短信息，只保留最新的一条
 */
void pfmSmsSaveEnableCheck();

/**
 *@brief delete all the Sms in table.
 */
status_t delAllSms();

/**
 * @brief 更新某一条短消息
 * @param id 消息的ID
 * @param info 要更新的信息
 * @return OK/ERROR
 */
status_t pfmSetSmsInfo(int32_t id, smsInfo_t *info);

/**
 *@brief add a msg to Sms table.
 *@param info – the sms info. Note: the id in info should be zero. If Sms added successful, the id should be write into info.
 */
int32_t addSms(smsInfo_t * info);

/**
 *@brief 获取草稿箱的消息及消息数目
 *@param idList，传NULL表示只获取消息数目，不用free，否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回草稿箱消息的总数目
 */
int32_t getDraftAllSms(tIdList *idList);

/**
 *@brief 获取已发送的消息及消息数目
 *@param idList，传NULL表示只获取消息数目，不用free，否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回发送消息的总数目
 */
int32_t getSendAllSms(tIdList *idList);

/**
 *@brief 获取发送成功的消息以及消息数目
 *@param idList 传NULL表示只获取消息数目，不用free, 否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回发送成功的消息数目
 */
int32_t getSendSuccessSms(tIdList *idList);

/**
 *@brief 获取发送失败的消息及消息数目
 *@param idList 传NULL表示只获取消息数目，不用free, 否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回发送失败的消息数目
 */
int32_t getSendFailedSms(tIdList *idList);

/**
 *@brief 获取正在发送的消息及消息数目
 *@param idList 传NULL表示只获取消息数目，不用free, 否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回正在发送的消息数目
 */
int32_t getSendingSms(tIdList *idList);

/**
 *@brief 获取收到的消息及消息数目
 *@param idList 传NULL表示只获取消息数目，不用free, 否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回收到的消息数目
 */
int32_t getReceivedAllSms(tIdList *idList);

/**
 *@brief 获取收到的已读消息及数目
 *@param 传NULL表示只是获取数量，不用free。否则回填id数目跟id集合,调用者需要ufree(idList->id)
 *@return 返回获取到的已读数目
 */
int32_t getReceivedReadedSms(tIdList *idList);

/**
 *@brief 获取收到的未读消息及数目
 *@param idList 传NULL表示只是获取数量，不用free。否则回填id数目跟id集合，调用者需要ufree(idList->id)
 *@return 返回收到的短消息未读数目
 */
int32_t getReceivedUnreadSms(tIdList *idList);

/*
 * @brief 上报有未读短信息
 */
void pfmSmsMissedInform();


/**
 * @brief 发短信的接口
 * @param id 消息的索引，这个索引是消息保存到数据库的ID
 * @param line 线路
 * @param number 对端号码
 * @param messageText 消息内容
 * @return OK/ERROR
 */
status_t pfmSmsSendRequest(int32_t id, int32_t line, char *number, char *messageText);

/**
 * @brief 收普通消息的回调函数注册
 * @param CallBack 回调函数
 * @param name 消息名
 * @return 无
 */
void pfmSmsPlainRecvCallBackRegister(const char *name, pfmSmsRecvFunc callBack);

/**
 * @brief 已读消息处理
 * @param id 消息的ID
 * @param info 要更新的信息
 */
void pfmSmsHasBeenReadReportProcess(smsInfo_t *smsInfo);


/**
 * @brief pfm SMS模块初始化
 * @param void
 * @return void
 */
void pfmSmsModuleInit();

/**
 * @brief pfm SMS模块取消初始化
 * @param void
 * @return void
 */
void pfmSmsModuleUnInit();

#ifdef  __cplusplus
}
#endif

#endif /* _SMS_H_ */
