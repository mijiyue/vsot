/**
 * @file imCall.c
 * @brief 负责处理通话相关的事件
 * @author Candy 2018-12-03
 */

#include "imCall.h"
#include "cfmApi.h"
#include "caApi.h"
#include "dmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imCallLogName = "vsot.imCore.Call";

/**
 * @brief 监听cfm按键事件变化
 * @param keyType 按键值
 * @param isDown 按键按下或者抬起
 * @return OK/ERROR
 */
STATIC status_t imCallKeyEventNotifyCb(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    char keyValue = 0;
    
    /*除了手柄键，其它键只处理抬起事件，*/
    if ((KEY_STATUS_PRESSED == status) && (keyType != KEY_HANDSET))
    {
        return OK;
    }
    
    vSotDebug(imCallLogName, "key=[%s].\n", cfmKeyCodeToString(keyType)); 

    switch (keyType)
    {
        case KEY_0:
        case KEY_1:
        case KEY_2:
        case KEY_3:
        case KEY_4:
        case KEY_5:
        case KEY_6:
        case KEY_7:
        case KEY_8:
        case KEY_9:
        case KEY_STAR:
        case KEY_POUND:
        {
            keyValue = dmKeyToChar(keyType);
            break;
        }
        default:
        {
            break;
        }
    }
    
    caKeyRequest(keyType, status, keyValue);
}

STATIC status_t imCallInfoChangedCb(int32_t chan, cfmCallInfo_t *callInfo)
{
    if (CALL_STATE_IDLE == callInfo->callState)
    {
        releaseCall(chan, "c66DemoUi");
    }
}
/**
 * @brief imCall向cfm注册自己的回调接口
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallRegisterToCfm()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, CFM_REGISTER_LOCAL_UI_NAME);
    imRegistry.onCallInfoChanged = imCallInfoChangedCb;
    imRegistry.onKeyEventNotify = imCallKeyEventNotifyCb;
    imRegistry.onCurrentCallChanged = NULL;

    imRegistry.onAudioDeviceModeChanged = NULL;
    imRegistry.onVideoDeviceModeChanged = NULL;
    imRegistry.onCallNotify = NULL;
    imRegistry.onCallreceived = NULL;
    imRegistry.onDTMFReceived = NULL;
    imRegistry.onConfInfoChanged = NULL;
    
    return cfmUiCbRegister(&imRegistry);
}

/**
 * @brief imCall取消注册到CFM
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallUnRegisterToCfm()
{
    return cfmUiCbUnRegister(CFM_REGISTER_LOCAL_UI_NAME);
}


/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit()
{
    imCallRegisterToCfm();

    vSotDebug(imCallLogName, "imCall init finished!\n");
    
    return OK;
}

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit()
{
    imCallUnRegisterToCfm();

    vSotDebug(imCallLogName, "imCall Uninit finished!\n");
    
    return OK;
}
