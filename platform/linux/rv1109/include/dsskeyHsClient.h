#ifndef _DSSKEY_HS_CLIENT_H_
#define _DSSKEY_HS_CLIENT_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    DSSKEY_HS_CLIENT_STATE_LINE = 0,
    DSSKEY_HS_CLIENT_STATE_CALL,
}dsskeyHsClientStateType_e;

typedef enum
{
    DSSKEY_HS_CLIENT_STATE_LINE_REGISTERED = 0,
    DSSKEY_HS_CLIENT_STATE_LINE_UNREGISTERED,
}dsskeyHsClientStateLineState_e;

typedef enum
{
    DSSKEY_HS_CLIENT_STATE_CALL_IDLE = 0,
    DSSKEY_HS_CLIENT_STATE_CALL_OUTGOING,
    DSSKEY_HS_CLIENT_STATE_CALL_INCOMING,
    DSSKEY_HS_CLIENT_STATE_CALL_ESTABLISHED,
}dsskeyHsClientStateCallState_e;

typedef struct
{
    char name[DSS_NAME_LEN_MAX];
    char localNum[DSS_NUMBER_LEN_MAX];
    dsskeyHsClientStateLineState_e state;
}dsskeyHsClientStateLineInfo_t;

typedef struct
{
    char remoteNum[DSS_NUMBER_LEN_MAX];
    dsskeyHsClientStateCallState_e state;
}dsskeyHsClientStateCallInfo_t;

typedef struct
{
    int32_t extId;
    int32_t line;
    dsskeyHsClientStateType_e type;
    union
    {
        dsskeyHsClientStateLineInfo_t lineInfo;
        dsskeyHsClientStateCallInfo_t callInfo;
    }u;
}dsskeyHsClientState_t;

/**
 * @brief 热点分机绑定dsskey
 * @param name 分机名字
 * @param number 分机号码
 * @param line 分机线路
 * @param extId 分机id
 * @return OK/ERROR
 */
extern status_t dsskeyHsClientBindKey(const char *name, const char *number, int32_t line, int32_t extId);
extern status_t dsskeyHsClientKeyEventProcess(int32_t keyIndex);
extern status_t dsskeyHsClientStateChanged(dsskeyHsClientState_t *hsClient);
extern status_t dsskeyHsClientParamStub(dsskeyHsClientState_t *hsClient);
extern void dsskeyHsClientNameGet(int32_t keyIndex, char *buf, size_t bufSize);
extern status_t dsskeyHsClientInfoGetThroughIdAndLine(int32_t extId, int32_t line, dsskeyHsClientInfo_t *hsClientInfo);
extern void dsskeyHsClientInit(void);
extern void dsskeyHsClientUninit(void);

#ifdef __cplusplus
}
#endif

#endif

