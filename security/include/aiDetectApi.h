
#ifndef _AI_DETECT_API_H_
#define _AI_DETECT_API_H_



#ifdef __cplusplus
extern "C"
{
#endif


typedef status_t (*vSotPersonDetetctConfigChangeCb)(bool_t enable);

typedef struct {
    uint32_t id;
    uint32_t score;
    time_t timestamp;
    char picturePath[64];
    bool_t detectTrigger;
}aiDetectValueInfo_t;


void aiDetectConfigChangeCbRegister(vSotPersonDetetctConfigChangeCb cb);

status_t aiDetectModuleInit();

status_t aiDetectConfigModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif


