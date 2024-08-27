/**
 * @file imApi.h
 * @brief imCore模块对外提供的接口
 * @author  Candy 2018-12-03
 */
#ifndef _IM_API_H_
#define _IM_API_H_

#include "coreBaseTypes.h"
#include "dmApi.h"
#include "cfmApi.h"
#include "pfmEvent.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define isdigit(__c__) ((unsigned char)((signed char)(__c__) - '0') < 10)

typedef enum
{
    IM_TONE_NONE = 0,
    IM_TONE_BOOT,          /* 开机 */
    IM_TONE_CMD_INPUT,     /* 进入命令行模式 */
    IM_TONE_INPUT_TRIGGER, /* 输入口触发 */
    IM_TONE_OUTPUT_TRIGGER,/* 输出口触发 */
    IM_TONE_TAMPER_TRIGGER,/* 防拆触发 */
    IM_TONE_READ_IP,       /* 报IP */
    IM_TONE_PSWD_OK,
    IM_TONE_PSWD_ERROR,
    IM_TONE_CARD_ISSUE,
    IM_TONE_CARD_REVOKE,
    IM_TONE_CARD_OK,
    IM_TONE_CARD_ERROR,
    IM_TONE_DOOR_LOCK,
    IM_TONE_DUAL_AUTH,  
    IM_TONE_KEY_TEST_OK,        /* 按键测试通过 */
    IM_TONE_TR069_CONN_SUCCESS, /* tr069连接成功 */
    IM_TONE_CALL_END,           /*ban outgoing */
    IM_TONE_RING_ERROR,         /*播放error.wav*/
    IM_TONE_TONE,               /*播放Tone音   */
    IM_TONE_RING,               /*播放指定铃声文件*/
    IM_TONE_RING_1KHZ_0DB,      /*播放1khz_0db.wav*/
    IM_TONE_DOOR_OPEN_OK,
    IM_TONE_DOOR_OPEN_ERROR,
    IM_TONE_DOOR_CLOSE,
    IM_TONE_DOOR_SENSON,
    IM_TONE_VMD_TRIGGER,
    IM_TONE_TEMP_ANOMALY,
    IM_TONE_HEALTH_ANOMALY,
    IM_TONE_MASK_ANOMALY,
    IM_TONE_NO_ENTRY,
    IM_TONE_NUCLEIC_ACID_ANOMALY,
    IM_TONE_PLEASE_PASS,
    IM_TONE_VERIFICATION_FAIL,
    IM_TONE_INQUIRE_FAIL,
    IM_TONE_NOISE_ALARM,
    IM_TONE_NET_CONN,
    IM_TONE_NET_DISCONN,
    IM_TONE_AI_DETECT_TRIGGER,
    IM_TONE_KEYWORD_ALARM,
    IM_TONE_MAX
    
}imToneType_e;

typedef enum
{
    IM_DEFAULT_SPK,
    IM_EXTERNAL_SPK_8_5,
    IM_EXTERNAL_SPK_8_10,
    IM_EXTERNAL_SPK_8_15,
    IM_EXTERNAL_SPK_4_10,
    IM_EXTERNAL_SPK_4_15,
    IM_EXTERNAL_SPK_4_20,
    IM_EXTERNAL_SPK_4_30,
}imSpkType_e;

/**
 * @brief 开关line out通道
 */
typedef void (*imCallLineOutEnableCb)(bool_t);
typedef void (*imCallSpkTypeChangedCb)(imSpkType_e);

typedef enum
{
    IM_INTERSPK_OFF,
    IM_INTERSPK_SW_ON,
    IM_INTERSPK_SW_OFF,
    IM_INTERSPK_MAX,
} imInterSpkOps_e;

typedef enum
{
    LINEIN_DISABLE_ONLY,                        /*关闭line in*/
    LINEIN_ENABLE_ONLY,                         /*开启line in*/
    LINEIN_ENABLE_AEC_DISABLE,                  /*开启line in同时关闭AEC*/
}lineInAndAecState_e;
/**
 * @brief 喇叭通道
 */
typedef void (*imCallInterSpkEnableCb)(imInterSpkOps_e);

/**
 * @brief 开关line in通道
 */
typedef void (*imCallLineInEnableCb)(bool_t);


/**
 * @brief 开关line in gpio
 */
typedef void (*imCallLineInGpioEnableCb)(bool_t);


/**
* @brief 注册给imCall的回调接口函数数据结构
* 
*/
void imSpkTypeChangeProcess(imSpkType_e type);


typedef struct 
{
    imCallSpkTypeChangedCb onSpkTypeChange;
    imCallLineOutEnableCb onLineOutEnable;
    imCallInterSpkEnableCb onInterSpkEnable;
    imCallLineInEnableCb onLineInEnable;
    imCallLineInGpioEnableCb onLineInGpioEnable;
}imCallCbRegistry_t;

/**
 * @brief 非通话的状态值
 */
typedef enum
{
    IMCORE_APP_STATE_IDLE = 0,
    IMCORE_APP_STATE_CMD,
    IMCORE_APP_STATE_ATE,
    IMCORE_APP_STATE_AGINGTEST,
    IMCORE_APP_STATE_LINEIN_ECHO,
    
}imCoreAppState_e;

#define IM_EVENT_DSSKEY_EVENT "IM_EVENT_DSSKEY_EVENT"

/**
* @brief 注册回调函数
*
*/
void imCallCbRegister(imCallCbRegistry_t *imCallCb);

/**
 * @brief 获取数字字符完整铃声文件路径的API
 * @param alphanum IP/字母数
 * @param fullPath 获取铃声文件完整路径的存储区
 * @param size 文件完整路径buf的大小
 * @return OK/ERROR
 */ 
status_t imToneAlphanumRingPathGet(char alphanum, char *fullPath, int32_t size);

/**
 * @brief 根据tone类型获取ringName
 * @param type tone类型
 * @return 铃声文件名
 */ 
char *imToneRingNameGetByType(imToneType_e type);

/**
 * @brief imCore提供给外界播放ring或tone的API
 * @param type tone的类型
 * @param ringName 铃声文件的名字,传NULL播放默认的铃声文件error.wav
 * @param path 铃声文件的的完整路径,传NULL时会根据ringName在铃声目录进行查找
 * @return OK/ERROR
 */
status_t imRingTonePlay(imToneType_e type, char *ringName, char *path);
status_t imTonePlay(cfmToneType_e toneType);
status_t imToneAndRingStop();
status_t imRingTonePlayWithTimes(imToneType_e type, char *name, char *path, int32_t times);
status_t imRingTonePlayWithReason(imToneType_e type, char *name, char *path, int32_t times, cfmRingReason_e reason);
status_t imToneGetRingPathByCurrentLang(char *fileName, char *fullPath, size_t size);
status_t imToneGetRingPathByHide(char *fileName, char *fullPath, int32_t size);


status_t imRingToneEndNotify(pfmEventChanged_t *pfmEvent);

/**
 * @brief imCore提供给外界停止ring和tone的API
 * @param type tone的类型
 * @return OK/ERROR
 */
status_t imRingToneStop(imToneType_e type);
status_t imRingToneStopWithReason(imToneType_e type, cfmRingReason_e reason);

/**
 * @brief imCore提供给外界播放ring或tone的API，3秒后停止
 * @param type tone的类型
 * @return OK/ERROR
 */
status_t imRingTonePlayWithoutStop(imToneType_e type);

/**
 * @brief 开始老化测试
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestStartProcess();

/**
 * @brief 退出老化测试
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestExitProcess();

/**
 * @brief 老化测试模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestModuleInit();

/**
 * @brief 老化测试模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestModuleUnInit();


/**
 * @brief imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleInit();

/**
 * @brief xgui进行imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleExtInit();

/**
 * @brief imCore模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleUnInit();

/**
 * @brief 获取line in使能情况
 * @param void
 * @param TRUE/FALSE
 **/
status_t imCoreGetEnableLineIn();

/**
 * @brief 设置老化测试标志位，并且控制灯的配置
 */
void imLedSetLedInfoAgingState(bool_t setValue);

/**
 * @brief 是否关闭AEC
 * @param void
 * @param 关闭:TRUE/不关闭:FALSE
 **/
status_t imCoreGetDisableAec();
/**
 * @brief 设置是否使能line in
 * @param TRUE/FALSE
 * @param 无
 **/
status_t imCoreSetEnableLineIn(lineInAndAecState_e stat);
/**
 * @brief 获取line in状态
 * @param  无
 * @return line in状态
 **/
lineInAndAecState_e imCoreGetLineInState();
/**
 * @brief 获取App状态
 * @param  无
 * @return line in状态
 **/
imCoreAppState_e imCoreAppCurrentStateGet();
/**
 * @brief 获取通话状态
 * @param  无
 * @return line in状态
 **/
cfmCallState_e imCoreCfmCallStateGet();

/**
* @brief 获取非Idle的通话数量
* @param 无
* @return active的通话个数
*/
int32_t imCallCallInfoGetActiveCallNum();

void imCoreKeyCbRegister(cfmKeyEventNotifyCb cb);

/**
 * @brief 注册给UI的回调接口函数，UI不处理的案件发送给此接口
 * 
 * @param keyType 按键值
 * @param status 按键状态
 * @return int32_t 
 */
int32_t imCallKeyEventNotifyCbForUi(vCoreKey_e keyType, vCoreKeyStatus_e status);

#ifdef __cplusplus
}
#endif

#endif

