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

#include "dsp/fh_vpu_mpi.h"
#include "isp/isp_common.h"
#include "isp/isp_api.h"
#include "isp/isp_enum.h"
#include "dsp_ext/FHAdv_Isp_mpi.h"
#include "dsp/fh_venc_mpi.h"
#include "dsp/fh_system_mpi.h"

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

#define YUV_MAX_LEN  1024*1024

STATIC FH_BOOL gRunning = FH_FALSE;
STATIC pthread_t gStreamThread = 0;

STATIC char *imAgingTestLogName = "vsot.imCore.agingTest";
STATIC mmStreamId_t gStreamId = -1;
STATIC bool_t agingTestState = FALSE;

STATIC void fhVideoIspVpuReconfig(void)
{
    FH_VPU_SIZE vpu_size;
    ISP_VI_ATTR_S isp_vi;

    FH_VPSS_Reset();
    API_ISP_Pause();
    API_ISP_Resume();

    FH_VPSS_GetViAttr(&vpu_size);
    API_ISP_GetViAttr(&isp_vi);
    if (vpu_size.vi_size.u32Width != isp_vi.u16PicWidth
        || vpu_size.vi_size.u32Height != isp_vi.u16PicHeight)
    {
        vpu_size.vi_size.u32Width = isp_vi.u16PicWidth;
        vpu_size.vi_size.u32Height = isp_vi.u16PicHeight;
        FH_VPSS_SetViAttr(&vpu_size);
    }

    API_ISP_KickStart();
    
}

STATIC void *fhVideoIspProcess()
{
    FH_SINT32 ret = 0;
    FH_SINT32 err_cnt = 0;
    FH_VENC_STREAM stream;
    unsigned char *start = NULL;
    FH_UINT8 *dst = NULL;
    int32_t readTotal = 0;
    FILE *yuv_file = NULL;
    int32_t len = CH0_WIDTH * CH0_HEIGHT * 3 / 2;
    
    dst = malloc(len);
    if (dst == NULL)
    {
        vSotInfo(imAgingTestLogName, "malloc error.");
        return NULL;
    }
    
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
        ret = API_ISP_Run();
        if (ret)
        {
            err_cnt++;
            ret = API_ISP_DetectPicSize();
            if (ret && err_cnt > ERR_CNT)
            {
                fhVideoIspVpuReconfig();
                err_cnt = 0;
            }

            if (ret > ERR_CNT*2)
            {
                dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_BLINK_FAST, DM_LED_COLOR_GREEN, 0, 0);
            }
        }
        else
        {
            err_cnt = 0;
            ret = FH_VENC_GetStream_Block(FH_STREAM_H264, &stream);
            if (ret == RETURN_OK)
            {
                len = stream.h264_stream.length;
                
                if ((readTotal+len) >= YUV_MAX_LEN)
                {
                    ftruncate(fileno(yuv_file), 0);
                    fseek(yuv_file, 0, SEEK_SET);
                    readTotal = 0;
                }
                
                fwrite(stream.h264_stream.start, 1, len, yuv_file);
                readTotal += len;
                FH_VENC_ReleaseStream(stream.h264_stream.chan);
            }
            else
            {
                vSotInfo(imAgingTestLogName, "FH_VPSS_GetChnFrame failed with %d.", ret);
            }

            dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
            
        }

        usleep(10000);
        
    }

    fclose(yuv_file);
    yuv_file = NULL;
    
    return NULL;
    
}

static int fhVideoCaptureStart()
{
    FH_SINT32 ret = RETURN_OK;
    FH_VPU_SIZE vi_pic;
    FH_VPU_CHN_CONFIG chn_attr;
    FH_VENC_CHN_CONFIG cfg_param;
    int32_t vpuChn = 0;
    int32_t encChn = 0;

    memset(&vi_pic, 0, sizeof(FH_VPU_SIZE));
    vi_pic.vi_size.u32Width = VIDEO_INPUT_WIDTH;
    vi_pic.vi_size.u32Height = VIDEO_INPUT_HEIGHT;
    ret = FH_VPSS_SetViAttr(&vi_pic);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_VPSS_SetViAttr failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_VPSS_SetViAttr ok.");
    }

    memset(&chn_attr, 0, sizeof(FH_VPU_CHN_CONFIG));
    chn_attr.vpu_chn_size.u32Width = CH0_WIDTH;
    chn_attr.vpu_chn_size.u32Height = CH0_HEIGHT;
    ret = FH_VPSS_SetChnAttr(vpuChn, &chn_attr);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_VPSS_SetChnAttr failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_VPSS_SetChnAttr ok.");
    }

    memset(&cfg_param, 0, sizeof(FH_VENC_CHN_CONFIG));
    cfg_param.chn_attr.enc_type                        = FH_NORMAL_H264;
    cfg_param.chn_attr.h264_attr.profile               = H264_PROFILE_MAIN;
    cfg_param.chn_attr.h264_attr.i_frame_intterval     = 50;
    cfg_param.chn_attr.h264_attr.size.u32Width         = CH0_WIDTH;
    cfg_param.chn_attr.h264_attr.size.u32Height        = CH0_HEIGHT;
    cfg_param.rc_attr.rc_type = FH_RC_H264_VBR;
    cfg_param.rc_attr.h264_vbr.init_qp = 35;
    cfg_param.rc_attr.h264_vbr.bitrate = CH0_BIT_RATE;
    cfg_param.rc_attr.h264_vbr.ImaxQP = 42;
    cfg_param.rc_attr.h264_vbr.IminQP = 28;
    cfg_param.rc_attr.h264_vbr.PmaxQP = 42;
    cfg_param.rc_attr.h264_vbr.PminQP = 28;
    cfg_param.rc_attr.h264_vbr.maxrate_percent = 200;
    cfg_param.rc_attr.h264_vbr.IFrmMaxBits = 0;
    cfg_param.rc_attr.h264_vbr.IP_QPDelta = 0;
    cfg_param.rc_attr.h264_vbr.I_BitProp = 5;
    cfg_param.rc_attr.h264_vbr.P_BitProp = 1;
    cfg_param.rc_attr.h264_vbr.fluctuate_level = 0;
    cfg_param.rc_attr.h264_vbr.FrameRate.frame_count = CH0_FRAME_COUNT;
    cfg_param.rc_attr.h264_vbr.FrameRate.frame_time  = CH0_FRAME_TIME;
    ret = FH_VENC_SetChnAttr(encChn, &cfg_param);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_SetChnAttr failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_SetChnAttr ok.");
    }

    ret = FH_VENC_StartRecvPic(encChn);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_StartRecvPic failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_StartRecvPic ok.");
    }

    ret = FH_SYS_BindVpu2Enc(vpuChn, encChn);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_BindVpu2Enc failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_BindVpu2Enc ok.");
    }

    ret = API_ISP_Resume();
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "API_ISP_Resume failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "API_ISP_Resume ok.");
    }

    gRunning = TRUE;
    pthread_create(&gStreamThread, NULL, fhVideoIspProcess, NULL);

    return 0;

}

STATIC status_t imVideoCaptureStop()
{
    FH_SINT32 ret = 0;
    
    gRunning = FALSE;

    if (0 != gStreamThread)
    {
        pthread_join(gStreamThread, NULL);
    }
    
    ret = API_ISP_Pause();
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "API_ISP_Pause failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "API_ISP_Pause ok.");
    }
    
    ret = FH_SYS_UnBindbySrc(0);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_UnBindbySrc failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_UnBindbySrc ok.");
    }

    ret = FH_SYS_UnBindbyDst(0);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_UnBindbyDst failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_SYS_UnBindbyDst ok.");
    }

    ret = FH_VENC_StopRecvPic(0);
    if (ret != RETURN_OK)
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_StopRecvPic failed with %d\n", ret);
    }
    else
    {
        vSotInfo(imAgingTestLogName, "FH_VENC_StopRecvPic ok.");
    }

}

STATIC status_t imVideoEchoStart(int32_t localRtpPort, char *remoteIp, int32_t remoteRtpPort)
{
    mmStreamParam_t param;

    vSotDebug(imAgingTestLogName, "video echo start");
    
    if (gStreamId >= 0)
    {
        vSotInfo(imAgingTestLogName, "already video echo.\n");
        return ERROR;
    }

    memset(&param, 0, sizeof(mmStreamParam_t));
    param.codec = MM_CODEC_H264;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_H264;
    param.codecInfo.codecParam[0].ingressPt = 117;
    param.codecInfo.codecParam[0].egressPt = 117;
    param.direction = MM_DIR_SENDONLY;
    param.bandWidth = 0;
    param.type = MM_STREAM_VIDEO;

    param.media.video.encVsize.width = 1280;
    param.media.video.encVsize.height = 720;
    param.media.video.encTargetBitrate = 2000000;
    param.media.video.encTargetFramerate = 25;
    param.media.video.codec.h264.profile = MM_VIDEO_PROFILE_H264_BASELINE;
    param.media.video.codec.h264.br = MM_VIDEO_BIT_RATE_2_MBPS;
    param.media.video.codec.h264.level = MM_H264_LEVEL_3_1;
    param.media.video.codec.h264.packetizationMode = MM_H264_PACK_MODE_SINGLE_NAL_UNIT;
    param.media.video.codec.h264.ppsLen = 0;
    param.media.video.codec.h264.spsLen = 0;
    
    param.rtp.ver = MM_IPV4;
    param.rtp.localRtpPort = localRtpPort;
    param.rtp.localRtcpPort = localRtpPort + 1;
    param.ingressPt = 117;
    param.rtp.remoteAddr.v4 = htonl(inet_addr(remoteIp));
    param.rtp.remoteRtpPort = remoteRtpPort;
    param.rtp.remoteRtcpPort = remoteRtpPort + 1;
    param.egressPt = 117;
    
    
    gStreamId = mmStreamCreate(&param);
    //if (OK == setPhoneVideoDevMode(VIDEO_DEV_FRONT_CAMERA))
    {
        return mmDeviceAttach(MM_DEV_VIDEO_FRONT_CAMERA, gStreamId);
    }

    vSotInfo(imAgingTestLogName, "video echo stream create error.\n");
    
    return ERROR;
}

STATIC status_t imVideoEchoStop()
{
    if (gStreamId < 0)
    {
        vSotInfo(imAgingTestLogName, "not in video echo state.\n");
        
        return ERROR;
    }
    
    mmDeviceDetach(gStreamId);
    mmStreamDestroy(gStreamId);
    setPhoneAudioDevMode(VIDEO_DEV_NONE);
    gStreamId = -1;

    vSotInfo(imAgingTestLogName, "video echo stop success.\n");
    
    return OK;
}

status_t imAgingTestStartProcess()
{
    int32_t remoteRtpPort = 0;
    int32_t localRtpPort = 0;
    char remoteIp[64];
    char temp1[64];
    char temp2[64];

    if (TRUE==agingTestState)
    {
        vSotInfo(imAgingTestLogName, "already aging Test, not process.\n");
        return OK;
    }
    
    imRingTonePlay(IM_TONE_INPUT_TRIGGER, imToneRingNameGetByType(IM_TONE_INPUT_TRIGGER), NULL);

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        fhVideoCaptureStart();
    }
    
    imAppSetAgingTestState(TRUE);

    agingTestState = TRUE;
    vSotInfo(imAgingTestLogName, "aging Test start success.\n");
    
    return OK;
}

status_t imAgingTestExitProcess()
{
    if (FALSE==agingTestState)
    {
        vSotInfo(imAgingTestLogName, "no need stop aging Test.\n");
        return OK;
    }
    
    imRingToneStop(IM_TONE_INPUT_TRIGGER);

    if (1 == configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SUPPORT_VIDEO))
    {
        //imVideoEchoStop();
        imVideoCaptureStop();
    }
    
    imAppSetAgingTestState(FALSE);

    agingTestState = FALSE;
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

/**
 * @brief 老化测试模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestModuleInit()
{
    vSotDebug(imAgingTestLogName, "imAgingTest init finished!\n");
    
    return OK;
}

/**
 * @brief 老化测试模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAgingTestModuleUnInit()
{
    vSotDebug(imAgingTestLogName, "imAgingTest Uninit finished!\n");
    
    return OK;
}

