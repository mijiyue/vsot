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

