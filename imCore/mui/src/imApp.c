/**
 * @file imApp.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-04
 */

#include "imApp.h"
#include "vSotBaseDefs.h"
#include "pfmEvent.h"
#include "uEvent.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imAppLogName = "vsot.imCore.app";

imCoreAppState_e imCoreAppGetCurrentState()
{
    return IMCORE_APP_STATE_IDLE;
}

status_t imCoreAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    return OK;
}


STATIC int32_t imAppPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        vSotDebug(imAppLogName, "param invalid\n");
        return -1;
    }

    switch (pfmEvent->type)
    {
        case PFM_LINE_REG_STATE:
        {
            break;
        }
        case PFM_NEW_UNREAD_MESSAGE:
        case PFM_NEW_UNREAD_MWI:
        case PFM_NEW_UNREAD_CALL:
        case PFM_MUTE_CONFIG_CHANGED:
        {
            /*do nothing*/
            vSotDebug(imAppLogName, "unread sms\n");
            break;
        }
        case PFM_PHONE_LOCK_CHANGED:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "phone locked\n");
            break;
        }
        case PFM_DND_MODE_CHANGED:
        case PFM_LINE_DND_CHANGED:
        case PFM_SPACE_DND_CHANGED:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "dnd changed\n");
            break;
        }
        case PFM_FWD_CONFIG_CHANGED:
        case PFM_ALWAYS_FWD_CHANGED:
        case PFM_BUSY_FWD_CHANGED:
        case PFM_NOANSWER_FWD_CHANGED:
        case PFM_AUTO_ANSWER_CHANGED:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "dnd changed\n");
            break;
        }
        case PFM_IP_CONFLICT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "dnd changed\n");
            break;
        }
        case PFM_MSG_SEND_RESULT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "send sms result\n");
            break;
        }
        case PFM_BACKLIGHT_CHANGED:
        {
            break;
        }
        case PFM_NET_CONNECTED:
        case PFM_NET_DISCONNECTED:
        case PFM_NET_IP_CHANGED:
        case PFM_IP_OBTAIN_SUCCESS:
        case PFM_IP_OBTAIN_FAILED:
        {
            break;
        }
        case PFM_SYS_REBOOT:
        {
            break;
        }
        case PFM_SYS_STARTED:
        {
            break;
        }
        case PFM_STUN_NAT_CHANGED:
        case PFM_AGENT_STATE_CHANGED:
        case PFM_WALLPAPER_CHANGED:
        case PFM_CLICK_TO_TALK_EVENT:
        {
            break;
        }
        case PFM_AUTOHEADSET_CONFIG_CHANGED:
        case PFM_MAC_CHECK_RESULT:
        case PFM_PHONE_LOCKDOWN:
        case PFM_MAC_SET_RESULT:
        case PFM_AGENT_SYNC_CHANGED:
        case PFM_DSSICON_CHANGED:
        case PFM_NOTIFY_PUSH_XML:
        {
            break;
        }
        case PFM_SSL_CONFIG_CHANGED:
        {
            break;
        }
        case PFM_CALL_FORWARDED:
        {
            break;
        }
        case PFM_USB_STATUS:
        {
            break;
        }
    }
    
    return 0;
}


/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit()
{
    uEventCare(PFM_EVENT_REPORT_NAME, imAppPfmEventProcessCb, NULL);
    vSotDebug(imAppLogName, "imApp init finished!\n");
    
    return OK;
}

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit()
{
    vSotDebug(imAppLogName, "imApp Uninit finished!\n");
    
    return OK;
}
