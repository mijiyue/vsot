/**
 * @file imAgingTest.c
 * @brief 老化测试相关处理
 * @author Candy 2019-04-28
 */


#include "imApi.h"
#include "imAppApi.h"
#include "imCoreMain.h"
#include "vSotBaseDefs.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "mmApi.h"
#include "dmApi.h"
#include "cameraApi.h"
#include "uMem.h"
#include "pfmRing.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

STATIC char *imAgingTestLogName = "vsot.imCore.agingTest";
STATIC bool_t agingTestState = FALSE;
STATIC FUNCPTR agingTestVideoStart = NULL;
STATIC FUNCPTR agingTestVideoStop = NULL;

status_t imAgingTestStartProcess()
{
    int32_t remoteRtpPort = 0;
    int32_t localRtpPort = 0;
    char remoteIp[64];
    char temp1[64];
    char temp2[64];
    char *nameStr = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    status_t ret = ERROR;

    if (TRUE==agingTestState)
    {
        vSotInfo(imAgingTestLogName, "already aging Test, not process.\n");
        return OK;
    }

    nameStr = imToneRingNameGetByType(IM_TONE_RING_1KHZ_0DB);
    memset(fullPath, 0, sizeof(fullPath));
    ret = imToneGetRingPathByHide(nameStr, fullPath, sizeof(fullPath));
    if (ret == OK && NULL != strstr(fullPath, nameStr))
    {
        imRingTonePlay(IM_TONE_RING_1KHZ_0DB, nameStr, fullPath);
    }
    else
    {
        imTonePlay(TONE_DIALING);
    }

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        if (agingTestVideoStart)
        {
            agingTestVideoStart();
        }
    }
    
    imAppSetAgingTestState(TRUE);

    agingTestState = TRUE;

    imLedSetLedInfoAgingState(TRUE);

    vSotInfo(imAgingTestLogName, "aging Test start success.\n");
    
    return OK;
}

status_t imAgingTestExitProcess()
{
    char fullPath[FILE_PATH_LEN_MAX];
    status_t ret = ERROR;

    if (FALSE==agingTestState)
    {
        vSotInfo(imAgingTestLogName, "no need stop aging Test.\n");
        return OK;
    }

    memset(fullPath, 0, sizeof(fullPath));
    ret = imToneGetRingPathByHide(imToneRingNameGetByType(IM_TONE_RING_1KHZ_0DB), fullPath, sizeof(fullPath));
    if (ret == OK && NULL != strstr(fullPath, imToneRingNameGetByType(IM_TONE_RING_1KHZ_0DB)))
    {
        imRingToneStop(IM_TONE_RING_1KHZ_0DB);
    }
    else
    {
        imRingToneStop(TONE_DIALING);
    }

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        if (agingTestVideoStop)
        {
            agingTestVideoStop();
        }
    }
    
    imAppSetAgingTestState(FALSE);

    agingTestState = FALSE;

    imLedSetLedInfoAgingState(FALSE);
    vSotInfo(imAgingTestLogName, "aging Test exit success.\n");
    
    return OK;
}

STATIC void imAgingTestKeyProcess(imCoreKeyEvent_t *keyEvent)
{
    if (NULL==keyEvent || KEY_STATUS_RELEASED!=keyEvent->status)
    {
        vSotDebug(imAgingTestLogName, "param error!\n");
        return;     
    }

    vSotInfo(imAgingTestLogName, " recv key=[%d]\n", keyEvent->key);

    imAgingTestExitProcess();
    if(0 == configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, "3"))
    {
        configApplySave();
    }
    imSpkTypeChangeProcess(IM_DEFAULT_SPK);
}

void imAppAgingTestCameraRegister(FUNCPTR videoStart, FUNCPTR videoStop)
{
    agingTestVideoStart = videoStart;
    agingTestVideoStop =  videoStop;
}

void imAppAgingTestEventCbRegister(uStatemachine_t *imAppStateMachine)
{
    if (NULL == imAppStateMachine)
    {
        vSotInfo(imAgingTestLogName, "param error\n");
        return;
    }
    
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_KEY, IMCORE_APP_STATE_AGINGTEST, (ufsmMethodCb)imAgingTestKeyProcess); 
}

