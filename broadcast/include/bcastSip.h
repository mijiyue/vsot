#ifndef _BROADCAST_SIP_H_
#define _BROADCAST_SIP_H_

#include "bcastMain.h"


#ifdef __cplusplus
extern "C"
{
#endif

#define BCAST_RING_INPUT     "b_input.mp3"
#define BCAST_RING_FAIL      "b_fail.mp3"
#define BCAST_RING_SUCCESS   "b_success.mp3"
#define BCAST_RING_SIP_MCAST "b_sipMcast.mp3"
#define BCAST_RING_RECORD_START "b_recordStart.mp3"
#define BCAST_RING_RECORD_STOP  "b_recordEnd.mp3"


/**
 * @brief sip处理返回结果
 */
typedef enum
{
    BCAST_SIP_RING_INPUT = 0,   /**< 提醒输入dtmf 按#键结束*/    
    BCAST_SIP_RING_FAIL,        /**< 提醒匹配失败 */   
    BCAST_SIP_RING_SUCCESS,     /**< 匹配成功提醒挂机生效 */
    BCAST_SIP_RING_SIP_MCAST,   /**< 通话转组播匹配成功提醒可以讲话 */
    BCAST_SIP_RING_RECORD_START,  /**< 录音开始 */
    BCAST_SIP_RING_RECORD_STOP,   /**< 录音结束 */
}bcastSipRingType_e;

/**
 * @brief sip处理返回结果
 */
typedef enum
{
    BCAST_SIP_CHECK_OFF = 0,      /**< 关闭检查 */   
    BCAST_SIP_CHECK_NORMAL,       /**< 正常dtmf检查 */ 
    BCAST_SIP_CHECK_RECORD_START, /**< 录音开始检查 */ 
    BCAST_SIP_CHECK_RECORD_STOP, /**< 录音开始检查 */
}bcastSipCheckType_e;



/**
 * @brief sip处理返回结果
 */
typedef enum
{
    BCAST_SIP_FAIL = 0,    /**< 失败 */   
    BCAST_SIP_PLAY,        /**< 播放 */ 
    BCAST_SIP_STOP,        /**< 停止 */ 
    BCAST_SIP_MCAST,       /**< 转组播 */ 
    BCAST_SIP_RECORD,      /**< 录音 */ 
    BCAST_SIP_LINEIN_ON,   /**< 控制linein on */
    BCAST_SIP_LINEIN_OFF,  /**< 控制linein on */
}bcastSipResult_e;

status_t bcastSipDtmfProcess(bcastDtmfEvent_t *dtmfInfo);


#ifdef __cplusplus
}
#endif

#endif

