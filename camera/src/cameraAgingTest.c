#include "cameraApi.h"
#include "vSotBaseDefs.h"
#include "dmApi.h"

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
STATIC char *cameraAgingTestLogName = "vsot.camera.agingTest";
STATIC int32_t gHandle = 0;
STATIC pthread_t gStreamThread = 0;


STATIC void *cameraVideoIspProcess()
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
        vSotInfo(cameraAgingTestLogName, "file open error.");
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
            vSotInfo(cameraAgingTestLogName, "FH_VPSS_GetChnFrame failed with %d.", ret);
            dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_OFF, DM_LED_COLOR_GREEN, 0, 0);
        }

        usleep(10000);
        
    }

    fclose(yuv_file);
    yuv_file = NULL;
    
    return NULL;
    
}

status_t cameraVideoCatchStart()
{
    int32_t ret = 0;

    gHandle = cameraVideoStart(0, IM_VIDEO_CHAN_0, NULL, IM_VIDEO_SOURCE_CALL);
    if (gHandle <= 0)
    {
        dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_BLINK_SLOW, DM_LED_COLOR_GREEN, 0, 0);
        vSotInfo(cameraAgingTestLogName, "failed with %d\n", ret);
        return ERROR;
    }
    else
    {
        vSotInfo(cameraAgingTestLogName, "successd with %d\n", ret);
    }

    gRunning = TRUE;
    pthread_create(&gStreamThread, NULL, cameraVideoIspProcess, NULL);

    return OK;

}

status_t cameraVideoCatchStop()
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
        vSotInfo(cameraAgingTestLogName, "failed with %d\n", ret);
    }
    else
    {
        vSotInfo(cameraAgingTestLogName, "successd with %d\n", ret);
    }
    gHandle = -1;
    
    return OK;
}


