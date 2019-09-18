/**
 *@file  btLineApi.h
 *
 *@brief 事件处理任务，执行一些不能阻塞调用者的工作
 *
 */
#ifndef _BT_LINE_API_H_
#define _BT_LINE_API_H_

#include "coreBaseTypes.h"
#include "ulist.h"
#include "mmDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_BT_CALL_NUM  1
#define  BT_LINE_TOTAL_DEFAULT  1
#define  BT_LINE_LOG_NAME   "btLine"

typedef enum {
    BT_OUTGOING = 0,
    BT_INCOMING
}btCallDir_e;

typedef enum
{
    BT_CALL_INVALID = 0,
    BT_CALL_INACTIVE,   //通话结束
    BT_CALL_ACTIVE,     //通话建立
    BT_CALL_HOLD,
    BT_CALL_DIALING,
    BT_CALL_ALERTING,
    BT_CALL_INCOMING,
    BT_CALL_WAITING,
    BT_CALL_CALL_HOLD_BY_RESPONSE,
}btCallStatus_e;

typedef enum
{
    BT_LINE_REGISTERED,
    BT_LINE_UNREGISTERED,
}btLineRegState_e;

typedef struct
{
    int32_t index;   //通话索引
    btCallDir_e dir; //通话方向
    btCallStatus_e status;
    int32_t mode;    //0 (Voice), 1 (Data), 2 (FAX)
    int32_t mpty;    //1 conference成员
    int32_t dtmfValue;
    char remoteNumber[64];

}btCallStateInfo_t;

typedef struct
{
    int ref;
    int  appChan;

    ulist_t streamList;

    bool_t localAnswer;  //本端接听
    bool_t localDial;    //本端拨号
    bool_t localHoldOn;  //本端hold
    bool_t localHoldOff; //本端解hold
    bool_t isCallEstablished;  //通话是否已经建立
    bool_t isRealChan;     //当前路是否是有效(AG拨号时初始化一条chan用来过渡)

    int32_t callTimerId;     //拨号超时定时器
    int32_t updateTimerId;  //更新超时定时器
    btCallStateInfo_t *callInfo;      //当前通话状态
    btCallStateInfo_t *updateCallInfo;//下一个通话状态
    void *md; 
}btCallAppInfo_t;

typedef struct
{
    btCallAppInfo_t   *btChan;
    int32_t index;
    bool_t  isActive; //当前路是否活跃
}btCallChanInfo_t;

typedef struct
{
    int32_t localRtpPort;
    int32_t remoteRtpPort;
}btRtpPortInfo_t;

typedef btCallAppInfo_t *BT_CALL_APP_HANDLE;
typedef status_t (*btLineCallProcessFunc)(void *);

typedef struct
{ 
    btLineCallProcessFunc makeCall;
    btLineCallProcessFunc closeCall;
    btLineCallProcessFunc acceptCall;
    btLineCallProcessFunc answerCall;
    btLineCallProcessFunc holdOn;
    btLineCallProcessFunc holdOff;
    btLineCallProcessFunc sendDtmf;
}btLineFuncSet_t;


void btCallStateInfoClear();
void btCallStateInfoModify(btCallStateInfo_t *info);
void btLineCallStateInfoChangeNotify();
void btLineCodecDeclare(mmCodec_e codec);
status_t btLineChanInfoAdd(BT_CALL_APP_HANDLE btChan, btCallStateInfo_t *callInfo);
status_t btLineChanInfoRemove(BT_CALL_APP_HANDLE btChan);
void btCallProcessCbRegister(btLineFuncSet_t *funcSet);
void btCallProcessCbRegister(btLineFuncSet_t *funcSet);
void btLineRecvRegisterState(btLineRegState_e btState);
void btLineModuleInit();

#ifdef __cplusplus
}
#endif

#endif


