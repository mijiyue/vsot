/**
 * @file imCore.c
 * @brief vSot的主处理函数
 * @author Candy 2018-12-03
 */

#include "imApi.h"
#include "imCall.h"
#include "imApp.h"
#include "imCmd.h"
#include "cfmApi.h"
#include "dmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imCoreLogName = "vsot.imCore.main";
STATIC bool_t gImCoreInitialized = FALSE;


/**
 * @brief 所有的按键都经过这里分发
 * @param keyType 按键值
 * @param isDown 按键按下或者抬起
 * @return OK/ERROR
 */
status_t imCoreKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    int32_t curCallChan = 0;
    
    vSotDebug(imCoreLogName, "key=[%s].\n", cfmKeyCodeToString(keyType));

    if (keyType>=KEY_DSSKEY_1 && keyType<=KEY_EXTERN_MAX)
    {
        /*dsskey键就不处理了*/
        return OK;
    }

    curCallChan = imCallCallInfoGetCurrentChan();
    curCallState = imCallCallInfoGetCallState(curCallChan);
    if (CALL_STATE_IDLE != curCallState)
    {
        /*通话中的键都给CA处理*/
        return imCoreCallKeyPrcocess(keyType, status);
    }
    else
    {
        curAppState = imCoreAppGetCurrentState();
        if (IMCORE_APP_STATE_IDLE != curAppState)
        {
            /*非通话中的按键都交给APP处理*/
            imCoreAppKeyPrcocess(keyType, status);
        }
        else
        {
            if ((keyType>=KEY_1) && (keyType<=KEY_POUND))
            {
                /*根据配置判断是开门还是拨号*/
                if (0)
                {
                }
                else
                {
                    return imCoreCallKeyPrcocess(keyType, status);
                }
            }
            else if (KEY_HOME==keyType && KEY_STATUS_LONGLONG_CLICKED==status)
            {
                imCoreCmdStartProcess();
            }
        }
    }

    return OK;
}



/**
 * @brief imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleInit()
{
    if (TRUE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already init!\n");
        return OK;
    }
    
    imAppModuleInit();
    imCallModuleInit();
    
    gImCoreInitialized = TRUE;
    vSotDebug(imCoreLogName, "imCore init finished!\n");
    
    return OK;
}

/**
 * @brief imCore模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleUnInit()
{
    if (FALSE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already uninit!\n");
        return OK;
    }
    
    imCallModuleUnInit();
    imAppModuleUnInit();

    gImCoreInitialized = FALSE;
    vSotDebug(imCoreLogName, "imCore uninit finished!\n");
    
    return OK;
}

