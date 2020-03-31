/**
 * @file egsDbApi.h
 * @brief EGS 数据库操作相关的接口
 * @author Candy 2020-03-30
 */

#ifndef _EGS_DB_API_H
#define _EGS_DB_API_H

#include "coreBaseTypes.h"
#include "storageApi.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_USERNAME_MAX_LEN       40
#define EGS_ACCESSCODE_MAX_LEN     40
#define EGS_CARD_ID_MAX_LEN        40
#define EGS_COMMENT_MAX_LEN        64
#define EGS_DEPARTMENT_MAX_LEN     64
#define EGS_NUMBER_MAX_LEN         40
#define EGS_PROFILE_MAX_LEN        64

typedef enum
{
    EGS_CARD_NORMAL,
    EGS_CARD_ADD,
    EGS_CARD_DEL,
    EGS_CARD_OPEN,
    
}egsCardType_e;

typedef enum
{
    EGS_CARD_VALID,
    EGS_CARD_INVALID,
    
}egsCardStatus_e;

typedef enum
{
    EGS_ACCESS_SOURCE_WEB,
    EGS_ACCESS_SOURCE_MANUAL,
    EGS_ACCESS_SOURCE_AP,
    
}egsAccessSource_e;

typedef enum
{
    EGS_ACCESS_EXEC_SUCCESS = 0,
    EGS_ACCESS_EXEC_ERROR = -1,
    EGS_ACCESS_EXISTING = -2,
    EGS_ACCESS_FULL = -3,
    EGS_ACCESS_NO_EXISTING = -4,
    EGS_ACCESS_INVALID_INFO = -5,
    
}egsAccessResult_e;

typedef struct
{
    int32_t id;
    egsCardType_e type;
    egsCardStatus_e status;
    uint32_t issuingTime;
    char owner[EGS_USERNAME_MAX_LEN];
    char cardId[EGS_CARD_ID_MAX_LEN];
    char otherInfo[EGS_COMMENT_MAX_LEN];
    
}egsCardInfo_t;

typedef struct
{
    int32_t id;
    int32_t profileId;
    int32_t doubleAuth;
    egsAccessSource_e source;
    egsCardStatus_e status;
    uint32_t issuingTime;
    char userName[EGS_USERNAME_MAX_LEN];
    char department[EGS_DEPARTMENT_MAX_LEN];
    char number[EGS_NUMBER_MAX_LEN];
    char secNumber[EGS_NUMBER_MAX_LEN];
    char subNumber[EGS_NUMBER_MAX_LEN];
    char accessCode[EGS_ACCESSCODE_MAX_LEN];
    char cardId[EGS_CARD_ID_MAX_LEN];
    char otherInfo[EGS_COMMENT_MAX_LEN];
    
}accessUsrInfo_t;

typedef struct
{
    int32_t id;
    int32_t active;
    char name[EGS_PROFILE_MAX_LEN];
    char date[EGS_PROFILE_MAX_LEN];
    char sTime[EGS_PROFILE_MAX_LEN];
    char eTime[EGS_PROFILE_MAX_LEN];
    
}egsProfileInfo_t;

typedef struct
{
    int32_t id;
    int32_t no;
    doorOpenType_e openType;
    doorOpenResult_e openResult;
    doorFailReason_e failReason;
    uint32_t openTime;
    char userName[EGS_USERNAME_MAX_LEN];
    char accessCode[EGS_ACCESSCODE_MAX_LEN];
    
}doorLogsInfo_t;

extern sDB *sDbPtr;

status_t egsProfileDbInit();
status_t egsSubSearchInfoFree(subSearchInfo_t *subSearch);

/**
 * @brief 获取访问列表的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t accessUsrListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e accessUsrInfoGetByIndex(int32_t rowIndex, accessUsrInfo_t *info);

/**
 * @brief 根据通话号码获取访问列表信息
 * @param number 号码
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByCallNumber(char *number, accessUsrInfo_t *info);

/**
 * @brief 根据位置号获取访问列表信息
 * @param number 号码
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByPositionNumber(char *number, accessUsrInfo_t *info);

/**
 * @brief 根据卡号获取访问列表信息
 * @param cardId
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByCardId(char *cardId, accessUsrInfo_t *info);

/**
 * @brief 添加访问列表信息
 * @param info 要添加的用户信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e accessUsrInfoAdd(accessUsrInfo_t *info);

/**
 * @brief 根据数据库索引更新用户信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e accessUsrInfoSetById(accessUsrInfo_t *info, int32_t id);

/**
 * @brief 删除所有访问列表信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e accessUsrInfoDelAll();

/**
 * @brief 删除指定的用户信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e accessUsrInfoDelById(int32_t id);

/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e egsCardInfoGetByIndex(int32_t rowIndex, egsCardInfo_t *info);

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e egsCardInfoGetByCardId(char *cardId, egsCardInfo_t *cardInfo);

/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e egsCardInfoAdd(egsCardInfo_t *info);

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsCardInfoSetById(egsCardInfo_t *info, int32_t id);

/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelAll();

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelById(int32_t id);



/**
 * @brief 获取访问权限个数
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsProfileListTotalGet();

/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
egsAccessResult_e egsProfileInfoGetById(int32_t id, egsProfileInfo_t *info);

/**
 * @brief 更新权限信息
 * @param info 要更新的信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsProfileInfoSetById(egsProfileInfo_t *info, int32_t id);

status_t egsProfileDbInit();

/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t doorLogsListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e doorLogsInfoGetByIndex(int32_t rowIndex, doorLogsInfo_t *info);

/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e doorLogsInfoAdd(doorLogsInfo_t *info);

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelAll();

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelById(int32_t id);

#ifdef __cplusplus
}
#endif

#endif

