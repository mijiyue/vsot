#ifndef HEADER_RECORD_ADAPTOR
#define HEADER_RECORD_ADAPTOR

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_ADAPTOR_EVENT    "RECORD_ADAPTOR_EVENT"


typedef enum
{
    RECORD_ADAPTOR_STATE_START = 0,
    RECORD_ADAPTOR_STATE_STOP,
}recordAdaptorState_e;

typedef struct
{
    recordAdaptorState_e state;
    int32_t chan;
    int32_t line;       /* 外线值 */
    char remoteNumber[E164_LEN_MAX];
    char recFile[URL_LEN_MAX];
}recordAdaptorEvent_t;

#define RECORD_ADAPTOR_NOTIFY_EVENT "RECORD_ADAPTOR_NOTIFY_EVENT"

typedef enum
{
    REC_ADPT_NOTIFY_RECORD_FAILED = 0,
    REC_ADPT_NOTIFY_RECORD_STOPPED,
    REC_ADPT_NOTIFY_INVALID_RECORD_SERVER_ADDR,
    REC_ADPT_NOTIFY_CONNECT_RECORD_SERVER_FAILED,
}recAdptNotify_e;

typedef struct
{
    int32_t chan;
    recAdptNotify_e notify;
}recAdptNotifyEvent_t;

void recordAdaptorNotifyEvent(int32_t chan, recAdptNotify_e notify);

/**
 * @brief 录音适配模块初始化接口
 * @param 无
 * @return 无
 */
void recordAdaptorInit();

/**
 * @brief 录音适配模块卸载接口
 * @param 无
 * @return 无
 */
void recordAdaptorUninit();

#ifdef __cplusplus
}
#endif

#endif

