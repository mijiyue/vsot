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

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* dsp configuration */
#ifndef VIDEO_INPUT_WIDTH
#define VIDEO_INPUT_WIDTH 1280
#endif

#ifndef VIDEO_INPUT_HEIGHT
#define VIDEO_INPUT_HEIGHT 720
#endif

/* channel 0 configuration */
#ifndef CH0_WIDTH
#define CH0_WIDTH 1280
#endif

#ifndef CH0_HEIGHT
#define CH0_HEIGHT 720
#endif

#ifndef CH0_BIT_RATE
#define CH0_BIT_RATE (4096*1024)
#endif

#ifndef CH0_FRAME_COUNT
#define CH0_FRAME_COUNT 25
#endif

#ifndef CH0_FRAME_TIME
#define CH0_FRAME_TIME 1
#endif

#ifndef ERR_CNT
#define ERR_CNT    5
#endif

#define IM_VIDEO_CHAN_0    0
#define YUV_MAX_LEN        1024*1024

STATIC bool_t gRunning = FALSE;
STATIC pthread_t gStreamThread = 0;

STATIC char *imAgingTestLogName = "vsot.imCore.agingTest";
STATIC bool_t agingTestState = FALSE;
STATIC int32_t gHandle = 0;

STATIC void *fhVideoIspProcess()
{
    int32_t ret = 0;
    int32_t index = -1;
    cameraH264StreamInfo_t h264_stream;
    int32_t readTotal = 0;
    FILE *yuv_file = NULL;
    int32_t len = CH0_WIDTH * CH0_HEIGHT * 3 / 2;
    int32_t i = 0;
    
    yuv_file = fopen("/tmp/test.264", "wb");
    if (NULL == yuv_file)
    {
        vSotInfo(imAgingTestLogName, "file open error.");
        return NULL;
    }
    else
    {
        ftruncate(fileno(yuv_file), 0);
        fseek(yuv_file, 0, SEEK_SET);
    }

    while (TRUE == gRunning)
    {
        memset(&h264_stream, 0, sizeof(cameraH264StreamInfo_t));
        ret = cameraH264StreamGetWithBlock(0, IM_VIDEO_CHAN_0, &h264_stream, index, gHandle);
        if (ret == OK)
        {
            index = h264_stream.chan;
            if (h264_stream.nalu_cnt > 0)
            {
                for (i=0; i<h264_stream.nalu_cnt; i++)
                {
                    len = h264_stream.nalu[i].length;
                
                    if ((readTotal+len) >= YUV_MAX_LEN)
                    {
                        ftruncate(fileno(yuv_file), 0);
                        fseek(yuv_file, 0, SEEK_SET);
                        readTotal = 0;
                    }
                    if (h264_stream.nalu[i].start)
                    {
                        fwrite(h264_stream.nalu[i].start, 1, len, yuv_file);
                        readTotal += len;
                    }
                }
            }
            else if (NULL != h264_stream.start)
            {
                fwrite(h264_stream.start, 1, h264_stream.length, yuv_file);
            }

            cameraVideoStreamRelease(0, IM_VIDEO_CHAN_0, index++);
            dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_BLINK_SLOW, DM_LED_COLOR_GREEN, 0, 0);
        }
        else
        {
            vSotInfo(imAgingTestLogName, "FH_VPSS_GetChnFrame failed with %d.", ret);
            dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_OFF, DM_LED_COLOR_GREEN, 0, 0);
        }

        usleep(10000);
        
    }

    fclose(yuv_file);
    yuv_file = NULL;
    
    return NULL;
    
}

static int fhVideoCatchStart()
{
    int32_t ret = 0;

    gHandle = cameraVideoStart(0, IM_VIDEO_CHAN_0, NULL);
    if (gHandle <= 0)
    {
        dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_BLINK_SLOW, DM_LED_COLOR_GREEN, 0, 0);
        vSotInfo(imAgingTestLogName, "imVideoCatchStart failed with %d\n", ret);
        return -1;
    }
    else
    {
        vSotInfo(imAgingTestLogName, "imVideoCatchStart successd with %d\n", ret);
    }

    gRunning = TRUE;
    pthread_create(&gStreamThread, NULL, fhVideoIspProcess, NULL);

    return 0;

}

STATIC status_t imVideoCatchStop()
{
    int32_t ret = 0;
    
    gRunning = FALSE;

    if (0 != gStreamThread)
    {
        pthread_join(gStreamThread, NULL);
    }

    ret = cameraVideoStop(0, IM_VIDEO_CHAN_0, gHandle);
    if (ret != OK)
    {
        vSotInfo(imAgingTestLogName, "imVideoCatchStop failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "imVideoCatchStop successd with %d\n", ret);
    }
    gHandle = -1;
    
    return OK;
}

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
    ret = pfmRingNameCheck(nameStr, fullPath);
    if (ret == OK)
    {
        imRingTonePlay(IM_TONE_RING_1KHZ_0DB, nameStr, fullPath);
    }
    else
    {
        cfmPlayTone(TONE_DIALING);
    }

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        fhVideoCatchStart();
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
    ret = pfmRingNameCheck(imToneRingNameGetByType(IM_TONE_RING_1KHZ_0DB), fullPath);
    if (ret == OK)
    {
        imRingToneStop(IM_TONE_RING_1KHZ_0DB);
    }
    else
    {
        cfmStopTone();
    }

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        imVideoCatchStop();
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


void imAppAgingTestEventCbRegister(uStatemachine_t *imAppStateMachine)
{
    if (NULL == imAppStateMachine)
    {
        vSotInfo(imAgingTestLogName, "param error\n");
        return;
    }
    
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_KEY, IMCORE_APP_STATE_AGINGTEST, (ufsmMethodCb)imAgingTestKeyProcess); 
}

