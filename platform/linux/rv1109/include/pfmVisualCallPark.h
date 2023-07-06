/**
 *@file pfmVisualCallPark.h
 *@brief visualCallPark通用API
 *@author hao.zheng
 *@date 2022-8-16
 */
 
#ifndef _PFM_VISUAL_CALL_PARK_H_
#define _PFM_VISUAL_CALL_PARK_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "pfmApi.h"
#include "pfmContact.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    PFM_VISUAL_PARK_STATE_INVALID = 0,
    PFM_VISUAL_PARK_STATE_TERMINATED,
    PFM_VISUAL_PARK_STATE_PARKED,
}pfmParkInfoState_e;


/**
 * @brief 获取CallPark的总数。
 * @return 返回CallPark总数，失败则为-1.
 */
int32_t getVisualCallParkInfoNums();


/**
 * @brief 获取指定序号的驻留信息状态
 * @param index CallParkList中的序号，从0开始
 * @return 返回CallParkinfo状态，失败则为AM_VISUAL_PARK_STATE_INVALID.
 */
pfmParkInfoState_e getVisualCallParkStateByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息parkerDisplay，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回parkerDisplay的拷贝，失败则为NULL.
 */
char *getVisualCallParkerDisplayByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息parkerUri，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回parkerUri的拷贝，失败则为NULL.
 */
char *getVisualCallParkerUriByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息ParkedDisplay，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回ParkedDisplay的拷贝，失败则为NULL.
 */
char *getVisualCallParkedDisplayByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息ParkedUri，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回ParkedUri的拷贝，失败则为NULL.
 */
char *getVisualCallParkedUriByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息线路
 * @param index CallParkList中的序号，从0开始
 * @return 返回info中的线路，失败则为PM_INVALID_LINE（-2）.
 */
int32_t getVisualCallParkLineByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息RetrieveNumber，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回RetrieveNumber的拷贝，失败则为NULL.
 */
char *getVisualCallParkRetrieveNumberByIndex(int32_t index);


/**
 * @brief 获取指定序号的驻留信息CallId，需要调用者自己释放。
 * @param index CallParkList中的序号，从0开始
 * @return 返回CallId的拷贝，失败则为NULL.
 */
char *getVisualCallParkCallIdByIndex(int32_t index);


#ifdef __cplusplus
}
#endif

#endif /* _PFM_VISUAL_CALL_PARK_H_ */
