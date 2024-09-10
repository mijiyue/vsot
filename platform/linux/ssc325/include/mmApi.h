/**
 *@file  mmApi.h
 *
 *@brief  Media Manager API
 *
 * 提供媒体管理的接口
 *
 */
#ifndef _MM_API_H_
#define _MM_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#include "mmVideoTypes.h"
#include "mmAudioTypes.h"
#include "mmCommon.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MM_SIGNAL_STANDARD_DESC_LEN_MAX 256
#define MM_EVENT_DEVICE_CONFIG      "MM_EVENT_DEVICE_CONFIG"

typedef int32_t mmDspId_t;

typedef enum mmAudioDevInputId_t{
    MM_ADUIO_INPUT_HANDSET_MIC    = 0,
    MM_ADUIO_INPUT_HEADSET_MIC    = 1,
    MM_ADUIO_INPUT_HANDSFREE_MIC  = 2,
}mmAudioDevInputId_t;

typedef enum mmAudioDevOutputId_t{
    MM_ADUIO_OUTPUT_HANDSET_SPK   = 0,
    MM_ADUIO_OUTPUT_HEADSET_SPK   = 1,
    MM_ADUIO_OUTPUT_HANDSFREE_SPK = 2,
}mmAudioDevOutputId_t;


#define MM_IS_VOICE_DEVICE_PARAM( paramId )   \
         (( (paramId) >= MM_PARAM_AUDIO_DEVICE_START ) && ( (paramId) < MM_PARAM_AUDIO_DEVICE_END ))

#define MM_IS_VIDEO_DEVICE_PARAM( paramId )   \
         (( (paramId) >= MM_PARAM_VIDEO_DEVICE_START ) && ( (paramId) < MM_PARAM_VIDEO_DEVICE_END ))

#define MM_IS_GENERIC_STREAM_PARAM( paramId ) \
         (( (paramId) >= MM_PARAM_GENERIC_STREAM_START ) && ( (paramId) < MM_PARAM_GENERIC_STREAM_END ))


typedef enum {
    MM_PARAM_AUDIO_DEVICE_START,
    MM_PARAM_AUDIO_DEVICE_BIND = MM_PARAM_AUDIO_DEVICE_START, /*mmAudioDeviceBind_t*/  
    MM_PARAM_AUDIO_DEVICE_MIC_MUTE,
    MM_PARAM_AUDIO_DEVICE_SPK_SILENT,
    MM_PARAM_AUDIO_DEVICE_STATUS_CHANGED,   /* 设备的状态发生改变，打开/关闭 */
    MM_PARAM_AUDIO_DEVICE_END,
    
    MM_PARAM_VIDEO_DEVICE_START,
    MM_PARAM_VIDEO_DEVICE_BIND = MM_PARAM_VIDEO_DEVICE_START, /*mmVideoDeviceBind_t*/
    MM_PARAM_VIDEO_DEVICE_DISPLAY_FREEZE,
    MM_PARAM_VIDEO_DEVICE_CAPTURE_FREEZE,
    MM_PARAM_VIDEO_DEVICE_END,

    MM_PARAM_GENERIC_STREAM_START,
    MM_PARAM_GET_STREAM_PARAM = MM_PARAM_GENERIC_STREAM_START, /*mmStreamParam_t*/
    MM_PARAM_GET_STREAM_TYPE,
    MM_PARAM_GET_AUDIO_INFO,    /*mmAudioStreamInfo_t*/
    MM_PARAM_GET_VIDEO_INFO,    /*mmVideoStreamInfo_t*/
    MM_PARAM_GENERIC_STREAM_END,
    MM_PARAM_DEVICE_CONFIG_CHANGED
}mmParamId_e;


typedef enum
{
    MM_TOPMODE_ISOLATE,           /* isolate a party from another party */
    MM_TOPMODE_ONEWAY,            /* one way simplex from A to B */
    MM_TOPMODE_TWOWAYS,           /* two way duplex */

}mmTopologyMode_e;

typedef enum
{
    MM_SIGNAL_NOTONE,
    MM_SIGNAL_DTMF0,
    MM_SIGNAL_DTMF1,
    MM_SIGNAL_DTMF2,
    MM_SIGNAL_DTMF3,
    MM_SIGNAL_DTMF4,
    MM_SIGNAL_DTMF5,
    MM_SIGNAL_DTMF6,
    MM_SIGNAL_DTMF7,
    MM_SIGNAL_DTMF8,
    MM_SIGNAL_DTMF9,
    MM_SIGNAL_DTMFS,
    MM_SIGNAL_DTMFH,
    MM_SIGNAL_DTMFA,
    MM_SIGNAL_DTMFB,
    MM_SIGNAL_DTMFC,
    MM_SIGNAL_DTMFD,

    MM_SIGNAL_TONE_START,
    MM_SIGNAL_DIAL = MM_SIGNAL_TONE_START,            /*拨号音         Dial tone*/
    MM_SIGNAL_ALERTING,        /*回铃音         Ringing tone*/
    MM_SIGNAL_BUSY,            /*忙音           Busy tone*/
    MM_SIGNAL_CONGESTION,      /*网络拥塞       Congestion tone*/        
    MM_SIGNAL_CALLWAITING,     /*呼叫等待       Call waiting tone */
    MM_SIGNAL_HOLDING,         /*呼叫保持       Holding tone*/
    MM_SIGNAL_ERROR,           /*错误提示音     */
    MM_SIGNAL_PROMPT,          //DSPSIG_STUTTER = 7,         /*语音留言提示音 */ 
    MM_SIGNAL_INFORMATION,     /*特殊信息提示音 Special information tone */  
    MM_SIGNAL_DIALRECALL,      /*回拨           Recall dial tone*/  
    MM_SIGNAL_MSGW,            /*信息           */
    MM_SIGNAL_HOWLER,          /*催挂音         Howler tone*/
    MM_SIGNAL_NUMUNOBTAIN,     /*空号           Number unobtainable tone*/
    MM_SIGNAL_WARN,            /*警告           Warning tone*/           
    MM_SIGNAL_RECORD,          /*录音           Record tone*/  
    MM_SIGNAL_INTERCOM,        /*DSPSIG_AUTOANSWER = 15,     自动应答       */ 
    MM_SIGNAL_MWIDIAL,         /*DSPSIG_MWIDIAL = 16,  mwi dialing tone  */ 
    MM_SIGNAL_TONE_MAX,

    MM_SIGNAL_FILE,   /**< @brief 通话中将指定音频文件流发给远端*/
}mmSignalId_e;

#define MM_SIGNAL_TONE_NUM  MM_SIGNAL_TONE_MAX-MM_SIGNAL_TONE_START

typedef enum
{
    MM_SIGNAL_STD_BELGIUM, //std_Belgium        = 0,
    MM_SIGNAL_STD_CHINA, //std_China          = 1,
    MM_SIGNAL_STD_GERMANY, //std_Germany        = 2, 
    MM_SIGNAL_STD_ISRAEL, //std_Israel         = 3,
    MM_SIGNAL_STD_JAPAN, //std_Japan          = 4,
    MM_SIGNAL_STD_NETHERLANDS, //std_Netherlands    = 5,
    MM_SIGNAL_STD_NORWAY, //std_Norway         = 6,
    MM_SIGNAL_STD_SOUTH_KOREA, //std_South_Korea    = 7,
    MM_SIGNAL_STD_SWEDEN, //std_Sweden         = 8, 
    MM_SIGNAL_STD_SWITZERLAND, //std_Switzerland    = 9, 
    MM_SIGNAL_STD_TAIWAN, //std_Taiwan         = 10, 
    MM_SIGNAL_STD_US, //std_United_States  = 11,
    MM_SIGNAL_STD_CZECH, //std_Czech          = 12,
    MM_SIGNAL_STD_UK, //std_United_Kingdom = 13,
    MM_SIGNAL_STD_SOUTH_AFRICA, //std_South_Africa   = 14,
    MM_SIGNAL_STD_AUSTRALIA, //std_Australia      = 15,
    MM_SIGNAL_STD_BRAZIL, //std_Brazil         = 16,
    MM_SIGNAL_STD_CROATIA, //std_Croatia        = 17,
    MM_SIGNAL_STD_CANADA, //std_Canada         = 18,
    MM_SIGNAL_STD_RUSSIA, //std_Russia         = 19,
    MM_SIGNAL_STD_CHILE, //std_Chile          = 20,
    MM_SIGNAL_STD_ITALY, //std_Italy          = 21,
    MM_SIGNAL_STD_AUSTRIA, //std_Austria       = 22,
    MM_SIGNAL_STD_DENMARK, //std_Denmark        = 23, 
    MM_SIGNAL_STD_FINLAND, //std_Finland         = 24,
    MM_SIGNAL_STD_FRANCE, //std_France          = 25,
    MM_SIGNAL_STD_GREECE, //std_Greece    = 26,
    MM_SIGNAL_STD_HUNGARY, //std_Hungary         = 27,
    MM_SIGNAL_STD_LITHUANIA, //std_Lithuania    = 28,
    MM_SIGNAL_STD_INDIA, //std_India         = 29, 
    MM_SIGNAL_STD_MEXICO, //std_Mexico        = 30, 
    MM_SIGNAL_STD_NEW_ZEALAND, //std_New_Zealand  = 31,
    MM_SIGNAL_STD_PORTUGAL, //std_Portugal          = 32,
    MM_SIGNAL_STD_SPAIN, //std_Spain = 33,
    
    
    MM_SIGNAL_STD_MAX, //std_Signal_max,

    MM_SIGNAL_STD_CUSTOM = 300, //std_Signal_max,
    
}mmSignalStandard_e;
typedef enum
{
    MM_RECORD_EVENT_PLAY_COMPLETED,       
    MM_RECORD_EVENT_FILE_FULL,            

}mmStreamRecordEvent_e;

/**
 * @brief 收到远端dtmf的行为
 */
typedef enum
{
    MM_RDTMF_TONE_NONE,  /*不播tone*/
    MM_RDTMF_TONE_LOCAL, /*本地的tone*/
    MM_RDTMF_TONE_DTMF,  /*dtmf tone*/
    
}mmRemoteDtmfAction_e;

/**
 * @brief 视频编解码失败的原因
 */
typedef enum
{
    MM_VIDEO_DECODER_UNSUPPORTED = 0,
    MM_VIDEO_DECODER_PARSE_ERROR,
    
    MM_VIDEO_ENCODER_UNSUPPORTED,
    
}mmVideoErrorType_e;

typedef enum
{
    MM_STREAM_EVENT_DTMF_DETECTED,  /**< @brief 参数为mmStreamDtmfDetectedEventParam_t */
        
    MM_STREAM_EVENT_RECORD_PLAY_COMPLETED, /**< @brief  参数为空 */       
    MM_STREAM_EVENT_RECORD_FILE_FULL,       /**< @brief 参数为空 */ 

    MM_STREAM_EVENT_I_FRAME_NOT_RECEIVED, /**< @brief  参数为mmStreamIntraFrameRequestEventParam_t，也可以为空，默认用sip info方式 */

    MM_STREAM_EVENT_VIDEO_ERROR,  /*视频编解码错误*/
    MM_STREAM_EVENT_RTP_DETECT_RESULT,  /* 检测stream上rtp是否存在的结果通知 */
    MM_STREAM_EVENT_RTP_LOST_RESULT,   /**< @brief stream上rtp丢失结果通知 */
    MM_STREAM_EVENT_PLAY_FILE_RESULT,   /* Stream播放媒体文件结果通知事件 */
    MM_STREAM_EVENT_KEYWORD_RESULT,    /**< @brief 关键字识别结果事件上报 */
}mmStreamEvent_e;

typedef enum
{
    MM_SIG_DIR_EGRESS = 0,
    MM_SIG_DIR_INGRESS, 
    MM_SIG_DIR_BOTH,
} mmSignalDir_e;


typedef struct
{
    bool_t AINoiseReductionTechnology;/* 智能降噪 */
    bool_t acousticEnclosure;     /* 隔音罩 */
    int32_t aecLevel;           /* 回声等级 0~2档*/
    double aecSpkGain;         /* 回声抑制值 范围 -20db - 20db */
    double aecMicGain;         /* 回声抑制麦克风增益 范围 -30db - 30db */
}mmDeviceConfig_t;

typedef enum
{
    MM_VOL_VOICE = 0, /*output，喇叭的音量*/
    MM_VOL_RING, /*不区分tone ring，还是wav ring*/

    MM_VOL_VOICE_INPUT, /*麦克的音量*/
    MM_VOL_TONE_RING,
    MM_VOL_WAV_RING,
    MM_VOL_SIDE_TONE,

    MM_VOL_MAX,
} mmVolumeType_e;

typedef enum
{
    MM_VOL_LEVEL_0 = 0,
    MM_VOL_LEVEL_1,
    MM_VOL_LEVEL_2, 
    MM_VOL_LEVEL_3,
    MM_VOL_LEVEL_4,
    MM_VOL_LEVEL_5,
    MM_VOL_LEVEL_6,
    MM_VOL_LEVEL_7,
    MM_VOL_LEVEL_8,
    MM_VOL_LEVEL_9,

    MM_VOL_LEVEL_MAX
} mmVolumeLevel_e;

typedef enum
{
    MM_REQUEST_INTRA_FRAME_BY_SIP_INFO,

    MM_REQUEST_INTRA_FRAME_MAX
} mmRequestIntraFrameWay_e;


typedef enum
{
    MM_RING_RESULT_SUCCESS = 0,
    MM_RING_RESULT_FAILED,
}mmRingResult_e;


typedef enum
{
    MM_IP_CAMERA_TYPE_REMOTE = 0,
    MM_IP_CAMERA_TYPE_LOCAL,
}mmIpCameraType_e;

typedef enum
{
    MM_NOISE_REDUCTION_CLOSE = 0,       /* 关闭降噪 */
    MM_NOISE_REDUCTION_HIGH,            /* 降噪等级高 */
    MM_NOISE_REDUCTION_MID,             /* 降噪等级中 */
    MM_NOISE_REDUCTION_LOW,             /* 降噪等级低 */
}mmNoiseReductionLevel_e;

typedef enum
{
    MM_NOISE_MODE_DEFAULT = 1,        /* 默认降噪模式 */
    MM_NOISE_MODE_AI,                 /* 智能降噪模式 */
}mmNoiseReductionMode_e;


typedef void (*mmStreamMonitorCb)(mmStreamId_t streamId,  unsigned char *buf, int32_t bufSize, void *handle);
typedef struct
{
    mmListenDirType_e streamDir;
    mmPacketType_e packetType;
    mmStreamMonitorCb monitorCb;
    void * handle;
}mmStreamHookInfo_t;

typedef struct mmAudioStreamInfo_t{  
    mmCodec_e codec;    /**< @brief 编解码器 */
    int32_t encBitrate; /**< @brief 当前的编码速率 */
    int32_t decBitrate; /**< @brief 当前的解码速率 */  
}mmAudioStreamInfo_t;

typedef struct mmVideoStreamInfo_t{  
    mmCodec_e codec;         /**< @brief 编解码器 */ 
    mmVideoSize_t encVsize;  /**< @brief 当前的编码的图像尺寸*/  
    int32_t encBitrate;      /**< @brief 当前的编码速率 */  
    int32_t encFramerate;    /**< @brief 当前的编码帧速率 */
    mmVideoSize_t decVsize;  /**< @brief 当前的解码的图像尺寸*/  
    int32_t decBitrate;      /**< @brief 当前的解码速率 */ 
    int32_t decFramerate;    /**< @brief 当前的解码帧速率 */
}mmVideoStreamInfo_t;


/*每种信号音最多支持MM_TONE_CADENCE_MAX个cadence，
每个cadence最多支持MM_TONE_FREQ_MAX个频率*/
#define MM_TONE_FREQ_MAX 4
#define MM_TONE_CADENCE_MAX 8
/**
 * @brief 某个cadence的具体描述
 */
typedef struct mmToneCadence_t
{
    int32_t freq[MM_TONE_FREQ_MAX]; /**< @brief 所使用的频率 */
    int32_t freqNumToUse;           /**< @brief 所使用的频率的个数 */
    int32_t modulation;     /*是否为调制信号，如果是，只会用到freq[0], freq[1]*/
    int32_t duration;       /*该cadence的持续事件，单位ms*/  
}mmToneCadence_t;

/**
 * @brief 某一种信号音的参数结构体
 */
typedef struct mmSignal_t
{
    int32_t cadenceNum; /**< @brief 该信号需要的cadence数量 */
    mmToneCadence_t toneCadence[MM_TONE_CADENCE_MAX];
}mmSignal_t;

/**
 * @brief 某个国家的所有信号音标准的结构体
 */
typedef struct mmSignalStandard_t
{
    mmSignal_t sig[MM_SIGNAL_TONE_NUM];
}mmSignalStandard_t;

typedef struct {
    int32_t duration;  //ms
    mmSignalDir_e direction;
    char filePath[FILE_PATH_LEN_MAX];
} mmSignalParam_t;

/**
 * @brief 设置语音媒体设备和麦克、喇叭的绑定关系的参数结构。
 */
typedef struct
{
    int32_t mic;
    int32_t spk;
}mmAudioDeviceBind_t;

/**
 * @brief DSP上报DTMF事件时的参数结构体
 */
typedef struct {
    mmSignalId_e sig;
}mmStreamDtmfDetectedEventParam_t;

/**
 * @brief DSP上报I帧缺失，向对端请求I帧的参数结构体
 */    
typedef struct 
{
    mmRequestIntraFrameWay_e way;
}mmStreamIntraFrameRequestEventParam_t;

/**
 * @brief DSP上报rtp检测结果
 */
typedef struct
{
    bool_t exist;   /* 是否有接收到rtp */
}mmStreamRtpDetectResult_t;

/**
 * @brief DSP上报rtp丢失事件的参数结构体
 */
typedef struct
{
    bool_t lost;   /**< @brief 是否丢失rtp */
    bool_t needCloseCall;   /**< @brief 是否需要关闭通话 */
}mmStreamRtpLostEventParam_t;

/**
 * @brief DSP上报给应用媒体流播放指定文件结束后的结果通知参数
 */
typedef struct
{
    char *playFile;     /* 播放的媒体文件完整路径 */
    bool_t success;     /* 是否播放成功 */
}mmStreamPlayFileResult_t;

/**
 * @brief 音频文件的操作类型
 */
typedef enum
{
    MM_PLAY_FILE_START,     /**< @brief 开始播放*/
    MM_PLAY_FILE_STOP,      /**< @brief 停止播放*/
}mmStreamPlayFileAction_e;

/**
 * @brief 音频文件的播放类型
 */
typedef enum
{
    MM_PLAY_LOCAL,              /**< @brief 本地播放*/
    MM_PLAY_REMOTE,             /**< @brief 远端播放*/
    MM_PLAY_LOCAL_AND_REMOTE,   /**< @brief 本地和远端同时播放*/
}mmStreamPlayType_e;

/**
 * @brief 播放源类型
 */
typedef enum
{
    MM_PLAY_SRC_FILE,              /**< @brief 音频文件*/
    MM_PLAY_SRC_TONE,              /**< @brief tone*/
}mmStreamPlaySrcType_e;

/**
 * @brief 播放音频相关的参数
 */
typedef struct
{
    mmStreamPlaySrcType_e srcType;  /**< @brief 播放源类型 */
    union
    {
        char *filePath;             /**< @brief 播放的媒体文件完整路径 */
        mmSignalId_e sig;         /**< @brief 播放tone类型 */
    }u;
    int32_t playTimes;          /**< @brief 播放次数，0:不限制播放的次数；>0:循环播放指定次数；<0:无效*/
    mmStreamPlayType_e type;    /**< @brief 播放类型 */
    mmStreamPlayFileAction_e action;    /**< @brief 音频文件的操作类型 */
}mmStreamPlayFileInfo_t;


/**
 * @brief MM模块上报给应用，录音相关事件的回调函数，由应用注册
 */
typedef void (*mmRecordEventCb)(mmStreamRecordEvent_e event, mmStreamId_t streamId);

/**
 * @brief MM模块上报给应用，检测到DTMF的回调函数，由应用注册
 */
typedef void (*mmStreamDtmfDetectedCb)(mmSignalId_e sig, mmStreamId_t streamId);

/**
 * @brief MM模块上报给应用，检测到DTMF的回调函数，由应用注册
 */
typedef void (*mmStreamIntraFrameRequestCb)(mmStreamId_t streamId);

/**
 * @brief MM模块上报给应用，检测到视频编解码失败的回调函数，由应用注册
 */
typedef void (*mmStreamVideoNotifyCb)(mmStreamId_t streamId, mmVideoErrorType_e reason);


/**
 * @brief 铃声播放结束结果通知回调，应用注册回调到mm模块
 */
typedef void (*mmRingResultNotifyCb)(const char *ringName, mmRingResult_e result, mmStreamId_t streamId);

/**
 * @brief MM模块上报给应用，检测rtp后的结果通知回调函数，由应用注册
 */
typedef void (*mmStreamRtpDetectNotifyCb)(mmStreamId_t streamId, bool_t exist);

/**
 * @brief MM模块上报给应用，检测rtp 丢失结果通知回调函数，由应用注册
 */
typedef void (*mmStreamRtpLostNotifyCb)(mmStreamId_t streamId, mmStreamRtpLostEventParam_t *rtpLost);

/**
 * @brief MM模块stream播放指定媒体文件结束后的通知回调函数，由应用注册
 */
typedef void (*mmStreamPlayFileResultNotifyCb)(mmStreamId_t streamId, mmStreamPlayFileResult_t *result);

/**
 * @brief 媒体流相关操作的回调函数
 */
typedef struct mmStreamOps_t {
    int32_t (*create)(mmDevId_t devId, const mmStreamParam_t *param);
    int32_t (*destroy)(int32_t streamId);
    int32_t (*modify)(int32_t streamId, const mmStreamParam_t *param);
    int32_t (*query)(int32_t streamId, mmParamId_e paramId, void *param);
    int32_t (*signal)(int32_t streamId, mmSignalId_e sig, mmSignalParam_t *param);
    int32_t (*attach)(int32_t streamId1, int32_t streamId2, mmTopologyMode_e mode);
    int32_t (*detach)(int32_t streamId1, int32_t streamId2, mmTopologyMode_e mode);
    status_t (*playFile)(mmStreamId_t streamId, mmStreamPlayFileInfo_t *playFileInfo);
}mmStreamOps_t;

/**
 * @brief 媒体设备相关操作的回调函数
 */
typedef struct mmDeviceOps_t{
    int32_t (*query)(mmDevId_t devId, mmParamId_e paramId, void *param);
    int32_t (*set)(mmDevId_t devId, mmParamId_e paramId, void *param);
    int32_t (*signal)(mmDevId_t devId, mmSignalId_e sig);
    int32_t (*attach)(mmDevId_t devId, int32_t streamId);
    int32_t (*detach)(mmDevId_t devId, int32_t streamId);
    int32_t (*change)(mmDevId_t newDevId);

    /* on为TRUE时，无限循环播放；on为FALSE时，停止播放 */
    int32_t (*ring)(mmDevId_t devId, const char *ringName, bool_t on);
    
    /* on为TRUE时 times>0播放指定次数后自动停止循环, times<=0非法；on为FALSE时，忽略times参数 */
    int32_t (*loopRing)(mmDevId_t devId, const char *ringName, bool_t on, int32_t times);   
    int32_t (*volume)(mmDevId_t devId, mmVolumeType_e type, mmVolumeLevel_e level);
}mmDeviceOps_t;

/**
 * @brief 录音相关操作的回调函数
 */
typedef struct mmStreamRecordOps_t {
    int32_t (*recordStart)(int32_t streamId, const char *recName, int32_t fileSize);
    int32_t (*recordResume)(int32_t streamId);
    int32_t (*recordStop)(int32_t streamId, bool_t pause);
    int32_t (*playRecordStart)(int32_t streamId, const char *playName);
    int32_t (*playRecordResume)(int32_t streamId);
    int32_t (*playRecordStop)(int32_t streamId, bool_t pause);
}mmStreamRecordOps_t;

/**
 * @brief DSP提供的初始化信号音的回调函数
 */
typedef int32_t (*mmSignalConfiguationCb)(mmSignalStandard_t *sig);

/**
 * @brief DSP注册时序提供的参数信息
 */
typedef struct
{
    bool_t handsetSuppoted; /**< @brief 是否支持手柄    */ 
    bool_t headsetSuppoted; /**< @brief 是否支持耳机    */
    bool_t handsfreeSuppoted; /**< @brief 是否支持免提    */
    
    bool_t frontCameraSupported; /**< @brief @brief 是否支持前置摄像头    */
    bool_t backCameraSupported; /**< @brief 是否支持后置摄像头    */
    
    bool_t usbCameraSupported;      /* 是否支持USB摄像头 */
    bool_t usbCameraSupportAudio;   /* USB摄像头是否支持语音 */
    int32_t usbCameraNumber;        /* 支持的camera数量 */
    
    mmVideoWindowMode_e supportSharedWin;  /**< @brief 是否支持共享window,默认共享  */

    bool_t fxsSupported; /**< @brief 是否支持FXS    */
    int32_t fxsNumber; /**< @brief 支持的FXS port的数量    */

    bool_t ipCameraSupported; /**< @brief 是否支持IP camera    */
    bool_t ipCameraSupportAudio; /**< @brief IP camera是否支持语音    */
    int32_t ipCameraNumber; /**< @brief 支持的IP camera的数量    */
    mmIpCameraType_e ipCameraType;  /* ipcamera的类型，用途(local/remote) */

    bool_t audioIvrSupported; /**< @brief 是否语音IVR   */
    int32_t audioIvrNumber; /**< @brief 支持的语音IVR的数量    */
    bool_t videoIvrSupported; /**< @brief 是否视频IVR     */
    int32_t videoIvrNumber; /**< @brief 支持的视频IVR的数量    */

    mmDirType_e audioDirection;
    mmDirType_e videoDirection;

    int32_t supportedCodecNum[MM_STREAM_TYPE_MAX];/**< @brief 支持的codec的数量*/
    bool_t supportedCodec[MM_MAX_CODECS];/**< @brief 支持的codec    */
    bool_t supportedVideoResolution[MM_VIDEO_RESOLUTION_MAX]; /**< @brief 支持的视频分辨率    */
    bool_t supportGroupListening;

    int32_t bandWidthMax; /**< @brief 支持(占用)的最大带宽*/
    mmVideoFrameRate_e framerateMax; /**< @brief 支持的最高帧速率*/
    mmCodecH264_t h264Max; /**< @brief 支持的H.264的最高参数*/
    bool_t supportedH264PackMode[MM_H264_PACK_MODE_MAX];    /* H264编码支持的打包模式 */
    
    mmCodecH265_t h265Cap;  /* H265支持的最大能力集 */
    
    bool_t supportRecord[MM_STREAM_TYPE_MAX]; /**< @brief 是否支持录音    */
    bool_t supportPlayRecord[MM_STREAM_TYPE_MAX];  /**< @brief 是否支持播放录音*/
    
    int32_t streamNumMax[MM_STREAM_TYPE_MAX]; /**< @brief 支持的stream的数量*/

    bool_t supportConf[MM_STREAM_TYPE_MAX]; /**< @brief 是否支持会议*/
    int32_t confMembersMax[MM_STREAM_TYPE_MAX]; /**< @brief 支持的会议的最大成员数*/

    bool_t supportRtpDetect;    /* dsp是否支持rtp检测功能 */

    mmStreamOps_t stream; /**< @brief stream相关操作的回调函数*/
    mmDeviceOps_t device; /**< @brief device相关操作的回调函数*/
    mmStreamRecordOps_t record; /**< @brief 录音相关操作的回调函数*/

    mmSignalConfiguationCb sigCfg; /**< @brief Signal configuration Callback.*/
}mmDspParam_t;


/********************************** Port **************************************/

/**
 * @brief 获取可用的port
 * @return 成功返回可用的port，失败返回0
 */
uint16_t mmRtpPortGet(void);

/**
 * @brief 释放通过mmRtpPortGet分配的port
 * @param port 需要释放的port值
 * @return 正常释放返回OK, 否则返回ERROR
 */
status_t mmRtpPortFree(uint16_t port);

/******************************** Stream **************************************/


char *mmStreamDirectionToString(mmDirType_e dir);

/**
 * @brief 通过stream ID 获取该stream所绑定的device的ID
 * @param streamId 需要获取其device ID的stream的ID
 * @return 返回该stream当前绑定的deviceId
 */
mmDevId_t mmDevIdGetByStreamId(mmStreamId_t streamId);

/**
 * @brief 通过stream ID 获取该stream是否已经和某个device绑定上了
 * @param streamId 需要获取其device ID的stream的ID
 * @return 已经绑定返回TRUE, 未绑定返回FALSE
 */
bool_t mmStreamBindedToDevStatusGet(mmStreamId_t streamId);


/**
 * @brief 供应用注册检测到DTMF的处理函数
 * @param cb 处理检测到的DTMF的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmStreamRegisterDtmfDetectedCb(mmStreamDtmfDetectedCb cb);

/**
 * @brief 供应用注册发送I帧请求的回调函数
 * @param cb 需要发送I帧请求的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmStreamRegisterIntraFrameRequestCb(mmStreamIntraFrameRequestCb cb);

/**
 * @brief 供应用注册视频编解码失败的通知的回调函数
 * @param cb 视频失败通知的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmStreamRegisterVideoNotifyCb(mmStreamVideoNotifyCb cb);

/**
 * @brief 应用注册stream上rtp检测结果通知回调函数，当dsp检测到stream上的rtp状态后通过回调通知应用
 * @param cb 通知的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmStreamRegisterRtpDetectNotifyCb(mmStreamRtpDetectNotifyCb cb);

/**
 * @brief 应用注册stream上rtp丢失结果通知回调函数，当dsp检测到stream上的rtp丢失或恢复后通过回调通知应用
 * @param cb 通知的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmStreamRegisterRtpLostNotifyCb(mmStreamRtpLostNotifyCb cb);

/**
 * @brief 向指定的stream播放信号音
 * @param streamId 需要播放信号音的stream的ID
 * @param sig 需要播放信号音的的ID
 * @param param 需要播放的信号音的参数
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamSignal(mmStreamId_t streamId, mmSignalId_e sig, mmSignalParam_t *param);

/**
 * @brief 向指定的stream播放DTMF
 * @param streamId 需要更新参数的stream的ID
 * @param dtmf  需要播放的DTMF(默认DTMF的duration为160，只向ingress方向播放，
                如果不符合要求，请用mmStreamSignal接口)
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamPlayDtmf(mmStreamId_t streamId, char dtmf);

/**
 * @brief 更新stream，可以在初始化好之后，销毁前的任何时间更新
 * @param streamId 需要更新参数的stream的ID
 * @param param 用于更新已有的stream的媒体参数的描述
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamUpdate(mmStreamId_t streamId, mmStreamParam_t *param);

/**
 * @brief 更新video stream 的显示窗口信息。
 * @param streamId 需要更新参数的stream的ID
 * @param window 对应的显示窗口的参数
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamVideoWindowUpdate(mmStreamId_t streamId, mmVideoWindow_t *window);

/**
 * @brief 查询stream的属性
 * @param paramId 需要查询的属性的ID
 * @param param 用于保存相应属性值的结构，根据属性ID的不同，其类型也不同
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamQuery(mmStreamId_t streamId, mmParamId_e paramId, void *param);

/**
 * @brief 将两个stream连接在一起，可以实现混音
 * @param streamId1 用于连接的第一个stream的ID
 * @param streamId2 用于连接的第二个stream的ID
 * @param mode 用于指定两个stream的连接方式，如果是单向的，表示将straam1连接到stream2上。
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamAttach(mmStreamId_t streamId1, mmStreamId_t streamId2, mmTopologyMode_e mode);

/**
 * @brief 将两个连接在一起的stream断开
 * @param streamId1 用于断开连接的第一个stream的ID
 * @param streamId2 用于断开连接的第二个stream的ID
 * @param mode 用于指定两个stream的断开方式，如果是单向的，表示将straam1到stream2的链接断开。
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamDetach(mmStreamId_t streamId1, mmStreamId_t streamId2, mmTopologyMode_e mode);

/**
 * @brief 创建并初始化一个新的stream
 * @param param 用于创建stream的参数描述
 * @return 返回streamId(从0开始累加，如果累加到变为负数时，再从0开始循环，最大
           值为int32_t值的最大正数)
 */
mmStreamId_t mmStreamCreate(mmStreamParam_t *param);

/**
 * @brief 销毁一个stream，销毁之后该stream不再可用
 * @param streamId 需要销毁的stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamDestroy(mmStreamId_t streamId);

/**
 * @brief 在stream中播放/停止文件
 * @param streamId stream的ID
 * @param playFileInfo 文件操作相关信息结构体
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamPlayFile(mmStreamId_t streamId, mmStreamPlayFileInfo_t *playFileInfo);


/****************************** Stream Param **********************************/

/**
 * @brief 通过fmtp初始化stream Param
 * @param devId 媒体设备类型
 * @param param 需要初始化的的stream param结构
 * @param codec 该fmtp所对应的codec
 * @param fmtp 用来初始化的fmtp字符串
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamParamInitWithFmtp(mmDevId_t devId, mmStreamParam_t *param, mmCodec_e codec, char *fmtp);

/**
 * @brief 通过远端offer/answer fmtp更新已经初始化过的stream Param
 * @param devId 媒体设备类型
 * @param param 需要更新的的stream param结构
 * @param codec 该fmtp所对应的codec
 * @param fmtp 用来更新的fmtp字符串
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamParamUpdateWithCapabilityFmtp(mmDevId_t devId, mmStreamParam_t *param, mmCodec_e codec, char *fmtp);

/**
 * @brief 获取指定stream上的Param数据；返回动态分配的mmStreamParam_t数据；
 * @param streamId 需要获取参数的stream 的ID
 * @return 返回新的stream Param结构的指针
 */
mmStreamParam_t *mmStreamGetParam(mmStreamId_t streamId);

/**
 * @brief mmStreamParam_t数据拷贝接口，动态分配内存会重新分配空间保存
 * @param dst 目的数据地址
 * @param src 原数据地址
 * @return 返回新克隆的stream Param结构的指针
 */
void mmStreamParamCopy(mmStreamParam_t *dst, const mmStreamParam_t *src);

/**
 * @brief 分配一个新的stream Param结构
 * @return 返回新分配的stream Param结构的指针
 */
mmStreamParam_t *mmStreamParamCreate();

/**
 * @brief 释放stream Param结构中动态分配的空间
 * @param param 需要释放的stream Param
 * @return 无
 */
void mmStreamParamResouceRls(mmStreamParam_t *param);

/**
 * @brief 销毁一个已有的stream Param结构
 * @param sp 需要释放的stream Param的指针
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmStreamParamDestroy(mmStreamParam_t *sp);

/**
 * @brief 获取指定stream当前direction属性值
 * @param streamId 需要获取参数的stream 的ID
 * @return mmDirType_e:当前stream的direction类型
 */
mmDirType_e mmStreamDirGet(mmStreamId_t streamId);

/**
 * @brief 获取指定stream当前所占用的dsp stream id值
 * @param streamId 需要获取参数的stream 的ID
 * @return dsp stream资源的id
 */
int32_t mmStreamDspStreamIdGet(mmStreamId_t streamId);

/**
 * @brief 设置指定stream的rtpDetect参数；注意：这里并不会立刻更新dsp，需要后续使用相关接口来实现更新dsp的作用
 * @param streamId 需要设置的stream的ID
 * @param needDetect 设置rtpDetect的值; TRUE/FALSE
 * @return OK/ERROR
 */
status_t mmStreamSetRtpDetect(mmStreamId_t streamId, bool_t needDetect);

/**
 * @brief 设置指定stream的direction参数；注意：这里并不会立刻更新dsp，需要后续使用相关接口来实现更新dsp的作用
 * @param streamId 需要设置的stream的ID
 * @param dir 新的direction参数值
 * @return OK/ERROR
 */
status_t mmStreamSetDirection(mmStreamId_t streamId, mmDirType_e dir);

/**
 * @brief 指定stream上关闭rtpkeepalive（不受相关配置的影响）
 * @param streamId 需要设置的stream的ID
 * @return OK/ERROR
 */
status_t mmStreamDisableRtpKeepAlive(mmStreamId_t streamId);

/**
 * @brief 设置指定stream的媒体数据接收和发送模式；注意：这里并不会立刻更新dsp，需要后续使用相关接口来实现更新dsp的作用
 * @param streamId 需要设置的stream的ID
 * @param mode 媒体接收和发送的模式
 * @return OK/ERROR
 */
status_t mmStreamSetTxRxMode(mmStreamId_t streamId, mmStreamTxRxMode_e mode);

/***************************** Media Config ***********************************/

/**
 * @brief 根据提供的参数，生成FMTP(工具类函数)
 * @param buf 用于存放生成的fmtp的buffer
 * @param h264 h.264特有的参数
 * @param bitRate 码率
 * @param frameRate 帧速率
 * @param resolution 分辨率
 * @param resAudioBand 是否预留语音的带宽
 * @return 成功返回对应的codec类型,失败返回ERROR
 */
int32_t mmH264FmtpGenerate(char *buf, mmCodecH264_t *h264, 
    int32_t bitRate, mmVideoFrameRate_e frameRate, 
    mmVideoResolution_e resolution, bool_t resAudioBand);

/**
 * @brief 通过MIME值，获取其对应的codec类型(不匹配channel参数)
 * @param mime 用于存放该类型的codec的MIME值
 * @return 成功返回对应的codec类型,失败返回ERROR
 */
mmCodec_e mmCodecGetByMimeLoosely(char *mime);

/**
 * @brief 通过MIME值，获取其对应的codec类型(完全匹配:mime/clockRate/channel)
 * @param mime 用于存放该类型的codec的MIME值
 * @return 成功返回对应的codec类型,失败返回ERROR
 */
mmCodec_e mmCodecGetByMime(char *mime);

/**
 * @brief 通过codec类型，返回其payload type值
 * @param codec 类型
 * @return 成功返回对应的codec的payload type值,失败返回ERROR
 */
int32_t mmCodecPayloadGet(mmCodec_e codec);
/**
 * @brief 通过codec类型，获取其MIME参数
 * @param codec 类型
 * @param buf 用于存放该类型的codec的MIME值
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmCodecMimeGet(mmCodec_e codec, char *buf);

/**
 * @brief 根据codec类型及远端的fmtp和本地配置，协商出fmtp
 * @param devId 媒体设备类型
 * @param codec 类型
 * @param fmtpRemote 远端的fmtp
 * @param fmtpNeg 用于存放协商好的fmtp
 * @return 成功返回OK,失败返回ERROR
 */
int32_t mmCodecFmtpNegotiation(mmDevId_t devId, mmCodec_e codec, char *fmtpRemote, char *fmtpNeg);
/**
 * @brief 通过codec类型，获取其FMTP参数
 * @param devId 媒体设备类型
 * @param codec 类型
 * @param buf 用于存放该类型的codec的fmtp值
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmCodecFmtpGet(mmDevId_t devId, mmCodec_e codec, char *buf);

/**
 * @brief 通过索引获取对应使能的codec的类型
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecSetsCount获取
 * @return 成功返回对应的codec类型,失败返回ERROR
 */
mmCodec_e mmConfigGetCodecByIndex(mmDevId_t devId, int32_t codecIndex);

/**
 * @brief 通过索引获取对应使能的codec的payload type值
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecSetsCount获取
 * @return 成功返回对应的codec的payload type值,失败返回ERROR
 */
 
int32_t mmCodecPayloadGetByIndex(mmDevId_t devId, int32_t codecIndex);

/**
 * @brief 通过索引获取对应使能的codec的mime参数
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecSetsCount获取
 * @param buf 用于存放该索引所指定的codec的mime值
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmCodecMimeGetByIndex(mmDevId_t devId, int32_t codecIndex, char *buf);

/**
 * @brief 通过索引获取对应使能的codec的fmtp参数
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecSetsCount获取
 * @param buf 用于存放该索引所指定的codec的fmtp值
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmCodecFmtpGetByIndex(mmDevId_t devId, int32_t codecIndex, char *buf);

/**
 * @brief 获取指定媒体设备所使能的codec的个数
 * @param devId 媒体设备类型
 * @return 返回使能的codec的个数
 */
int32_t mmConfigCodecSetsCount(mmDevId_t devId);

/**
 * @brief 通过索引获取对应媒体设备支持的codec的字符串描述
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecCapabilitySetsCount获取
 * @return 成功返回该索引所指定的codec的字符串描述,失败返回NULL
 */
char *mmCodecCapabilityCodecStringGetByIndex(mmDevId_t devId, int32_t codecIndex);

/**
 * @brief 通过索引获取对应媒体设备支持的codec
 * @param devId 媒体设备类型
 * @param codecIndex 使能的codec的索引，从0开始，最大值可以通过mmCodecCapabilitySetsCount获取
 * @return 成功返回该索引所指定的codec,失败返回-1
 */
mmCodec_e mmCodecCapabilityCodecGetByIndex(mmDevId_t devId, int32_t codecIndex);

/**
 * @brief 获取指定媒体设备支持的codec的个数
 * @param devId 媒体设备类型
 * @return 返回该媒体设备能支持的所有codec的个数
 */
int32_t mmCodecCapabilitySetsCount(mmDevId_t devId);

/**
 * @brief 获取当前系统支持的codec中指定顺序codec的名字
 * @param type 媒体类型(MM_STREAM_AUDIO/MM_STREAM_VIDEO)
 * @param index 要获取的codec索引; 0~N
 * @return 成功：返回对应的codec的名字（例如:PCMU） 失败：空字符串.
 */
const char *mmGetSysSupportedCodecStringByIndex(mmStreamType_e type, int32_t index);

/**
 * @brief 获取当前系统支持的codec中指定顺序codec的值
 * @param type 媒体类型(MM_STREAM_AUDIO/MM_STREAM_VIDEO)
 * @param index 要获取的codec索引; 0~N
 * @return 成功：返回对应的codec(类型mmCodec_e); 失败：返回MM_CODEC_INVALID.
 */
mmCodec_e mmGetSysSupportedCodecByIndex(mmStreamType_e type, int32_t index);

/**
 * @brief 获取当前系统支持的codec的个数
 * @param type 媒体类型(MM_STREAM_AUDIO/MM_STREAM_VIDEO)
 * @return 返回该支持的所有codec的个数; 0:表示没有支持的codec
 */
int32_t mmGetSysSupportedCodecNum(mmStreamType_e type);

/**
 * @brief 通过索引获取对应媒体设备支持的视频编码分辨率的字符串描述
 * @param devId 媒体设备类型
 * @param resoIndex 分辨率的索引，从0开始，最大值可以通过mmVideoResolutionCapabilityGetCount获取
 * @return 成功返回该索引所指定的视频编码分辨率的字符串描述,失败返回NULL
 */
char *mmVideoResolutionCapabilityStringGetByIndex(mmDevId_t devId, int32_t resoIndex);

/**
 * @brief 通过索引获取对应媒体设备支持的视频编码分辨率
 * @param devId 媒体设备类型
 * @param resoIndex 分辨率的索引，从0开始，最大值可以通过mmVideoResolutionCapabilityGetCount获取
 * @return 成功返回该索引所指定的分辨率,失败返回-1
 */
mmVideoResolution_e mmVideoResolutionCapabilityGetByIndex(mmDevId_t devId, int32_t resoIndex);

/**
 * @brief 获取指定视频媒体设备支持的视频编码分辨率的个数
 * @param devId 媒体设备类型
 * @return 返回该媒体设备能支持的视频编码分辨率的个数
 */
int32_t mmVideoResolutionCapabilityGetCount(mmDevId_t devId);

/**
 * @brief 获取指定视频媒体设备支持的H264封包模式的个数
 * @param devId 媒体设备类型
 * @return 返回该媒体设备能支持的H264封包模式的个数
 */
int32_t mmH264PacketizationModeSupportedNumGet(mmDevId_t devId);

/**
 * @brief 通过索引获取对应媒体设备支持的H264封包类型
 * @param devId 媒体设备类型
 * @param index 支持的封包模式索引，从0开始，最大值可以通过mmH264PacketizationModeSupportedNumGet获取
 * @return 成功返回该索引所指定的封包模式,失败返回-1
 */
mmH264PacketizationMode_e mmH264PacketizationModeSupportedGetByIndex(mmDevId_t devId, int32_t index);

/**
 * @brief 获取指定视频媒体设备支持的H264 profile的个数
 * @param devId 媒体设备类型
 * @return 返回支持的H264 profile的个数
 */
int32_t mmH264ProfileSupportedNumGet(mmDevId_t devId);

/**
 * @brief 通过索引获取对应媒体设备支持的H264 profile
 * @param devId 媒体设备类型
 * @param index 支持的profile索引，从0开始，最大值可以通过mmH264ProfileSupportedNumGet获取
 * @return 成功返回该索引所指定的封包模式,失败返回-1
 */
mmVideoH264Profile_e mmH264ProfileSupportedGetByIndex(mmDevId_t devId, int32_t index);
/**
 * @brief 检查codec是否是语音编码
 * @param codec 类型
 * @return TRUE/FALSE
 */
bool_t mmCodecIsAudio(mmCodec_e codec);

/**
 * @brief 检查codec是否是视频编码
 * @param codec 类型
 * @return TRUE/FALSE
 */
bool_t mmCodecIsVideo(mmCodec_e codec);

/******************************** Device **************************************/

/**
 * @brief 设置某个device的铃声播放或者语音通道的音量
 * @param devId 需要设置音量的device的ID
 * @param type 需要设置的音量的类型，目前支持设置铃声以及通话听筒的音量
 * @param level 需要设置的音量的等级，支持0到9，DSP需要根据实际映射为合适的值。
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceVolumeSet(mmDevId_t devId, mmVolumeType_e type, mmVolumeLevel_e level);

/**
 * @brief 在某个device的播放ring
 * @param devId 需要播放ring的device的ID
 * @param ringName 需要播放的ring的name
 * @param playTimes 循环播放的次数；<=0无限循环；>0播放指定次数
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceRingPlay(mmDevId_t devId, const char *ringName, int32_t playTimes);

/**
 * @brief 在某个device的停止播放ring
 * @param devId 需要停止播放ring的device的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceRingStop(mmDevId_t devId);

/**
 * @brief 供应用注册铃声播放结束后的结果通知的回调函数
 * @param cb 应用注册的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmRingResultCbRegister(mmRingResultNotifyCb cb);

/**
 * @brief DSP铃声播放结果通知MM接口
 * @param dspId 播放铃声的dsp ID
 * @param name 播放的铃声
 * @param result 铃声播放结果
 * @return 无
 */
void mmRingResultInform(mmDspId_t dspId, const char *name, mmRingResult_e result);
void mmRingResultInformWithStreamId(mmDspId_t dspId, int32_t dspStreamId, const char *name, mmRingResult_e result);


/**
 * @brief 在某个device的播放tone
 * @param devId 需要播放tone的device的ID
 * @param tone 需要播放的tone的类型
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceTonePlay(mmDevId_t devId, mmSignalId_e tone);

/**
 * @brief 在某个device的停止播放tone
 * @param devId 需要停止播放tone的device的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceToneStop(mmDevId_t devId);

/**
 * @brief 查询某个device的参数信息
 * @param devId 需要查询的device的ID
 * @param parmId 需要查询的参数的ID
 * @param parm 用于存放参数的结构体指针，结构体的类型参考mmParamId_e的注释
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceQuery(mmDevId_t devId, mmParamId_e paramId, void *param);

/**
 * @brief 设置或者修改某个device的参数信息，比如video device所选用的摄像头，
          audio设备所连接的MIC，喇叭等
 * @param devId 需要设置或者修改的device的ID
 * @param parmId 需要设置或者修改的参数的ID
 * @param parm 用于存放参数的结构体指针，结构体的类型参考mmParamId_e的注释
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceSet(mmDevId_t devId, mmParamId_e paramId, void *param);

/**
 * @brief 挂接某个stream到指定的device上
 * @param devId 该device的ID
 * @param streamId 需要挂接的stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceAttach(mmDevId_t devId, mmStreamId_t streamId);

/**
 * @brief 从该device上分离某个stream
 * @param devId 该device的ID
 * @param streamId 需要分离的stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDeviceDetach(mmStreamId_t streamId);

/**
 * @brief 打开或者关闭语音设备的mic
 * @param devId 该device的ID
 * @param mute true为关闭麦克的收音，false为恢复麦克的收音
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmAudioDeviceMicMute(mmDevId_t devId, bool_t mute);



/**
 * @brief 打开或者关闭语音设备喇叭
 * @param devId 该device的ID
 * @param silent true为关闭喇叭的播放，false为恢复喇叭的播放
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmAudioDeviceSpkSilent(mmDevId_t devId, bool_t silent);

/**
 * @brief 切换话机的语音通道,包括手柄，免提，耳机,仅适用于话机，且只可在话机支持
          的语音通道之间切换。
 * @param devId 新的device的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmPhoneAudioModeSet(mmDevId_t devId);

/**
 * @brief 打开或者关闭所有语音设备的mic,包括手柄，免提，耳机
 * @param mute true为关闭麦克的收音，false为恢复麦克的收音
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmPhoneMute(bool_t mute);
/**
 * @brief 打开或者关闭语音设备喇叭(包括手柄，免提，耳机)
 * @param silent true为关闭喇叭的播放，false为恢复喇叭的播放
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmPhoneSilent(bool_t silent);

/**
 * @brief 冻结或者取消冻结显示设备
 * @param devId 该device的ID
 * @param freeze true为冻结视频的显示，false为恢复视频的显示
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmVideoDeviceDisplayFreeze(mmDevId_t devId, bool_t freeze);
/**
 * @brief 冻结或者取消冻结视频采集设备
 * @param devId 该device的ID
 * @param freeze true为冻结视频的采集，false为恢复视频的采集
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmVideoDeviceCaptureFreeze(mmDevId_t devId, bool_t freeze);

/**
 * @brief 设备的打开或关闭状态改变
 * @param devId 该device的ID
 * @param turnOn TRUE为打开，FALSE为关闭
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmAudioDeviceStatusChanged(mmDevId_t devId, bool_t turnOn);

/******************************** Record **************************************/

/**
 * @brief 供应用注册其关心的录音相关的事件的处理函数
 * @param cb 事件处理的回调函数
 * @return 成功返回OK, 失败返回ERROR
 */
status_t mmRecordRegisterEventCb(mmRecordEventCb cb);

/**
 * @brief 获取MM是否支持录音、录像
 * @param devId 媒体设备类型，对于语音是指播放录音，对于视频是指播放录像
 * @return 支持返回TURE,不支持返回FALSE
 */
bool_t mmIsSupportedRecord(mmDevId_t devId);

/**
 * @brief 获取MM是否支持播放录音、录像
 * @param devId 媒体设备类型，对于语音是指播放录音，对于视频是指播放录像
 * @return 支持返回TURE,不支持返回FALSE
 */
bool_t mmIsSupportedPlayRecord(mmDevId_t devId);

/**
 * @brief 在指定媒体流上开始录音
 * @param streamId 该stream的ID
 * @param recName 存储录音数据的文件
 * @param fileSize 存储录音数据的文件的最大长度(KB为单位)，-1表示不做限制
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmRecordStart(mmStreamId_t streamId, char *recName, int32_t fileSize);

/**
 * @brief 在指定媒体流上开始播放录音
 * @param streamId 该stream的ID
 * @param playName 需要播放的录音文件
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmPlayRecordStart(mmStreamId_t streamId, char *playName);

/**
 * @brief 在指定媒体流上先播放录音，再开始录音
 * @param streamId 该stream的ID
 * @param playName 需要播放的录音文件
 * @param recName 存储录音数据的文件
 * @param fileSize 存储录音数据的文件的最大长度(KB为单位)，-1表示不做限制
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmPlayAndRecordStart(mmStreamId_t streamId, char *playName, 
    char *recName, int32_t fileSize);

/**
 * @brief 暂停指定媒体流上的录音或者播放录音
 * @param streamId 该stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmRecordPause(mmStreamId_t streamId);

/**
 * @brief 恢复指定媒体流上的录音或者播放录音
 * @param streamId 该stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmRecordResume(mmStreamId_t streamId);

/**
 * @brief 停止指定媒体流上的录音或者播放录音
 * @param streamId 该stream的ID
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmRecordStop(mmStreamId_t streamId);

/*************************** device ops and callbacks *************************/

/**
 * @brief DSP检测到的信号的处理函数
 * @param dspStreamId 产生录音相关事件的stream的ID
 * @param sig 在该stream检测到的信号
 * @return 成功返回OK，失败返回ERROR
 */
void mmStreamSignalDetectedInform(mmDspId_t dspId, int32_t dspStreamId, mmSignalId_e sig);
/*Deprecated, 逐渐废弃，改为非阻塞调用mmStreamSignalDetectedInform，也可以利用mmStreamEventInform*/ 
void mmStreamSignalDetectedProcess(mmDspId_t dspId, int32_t dspStreamId, mmSignalId_e sig);

/**
 * @brief DSP上报的录音相关的事件处理函数
 * @param dspStreamId 产生录音相关事件的stream的ID
 * @param event 该stream产生的录音相关的event
 * @return 成功返回OK，失败返回ERROR
 */
void mmStreamRecordEventInform(mmDspId_t dspId, int32_t dspStreamId, mmStreamRecordEvent_e event);
/*Deprecated, 逐渐废弃，改为非阻塞调用mmStreamRecordEventInform，也可以利用mmStreamEventInform*/ 
void mmStreamRecordEventProcess(mmDspId_t dspId, int32_t dspStreamId, mmStreamRecordEvent_e event);

/**
 * @brief DSP上报的stream相关的事件处理函数
 * @param dspId 产生事件的dsp id
 * @param dspStreamId 产生相关事件的stream的ID
 * @param event 该stream产生的相关event
 * @param param 产生的event所带参数; 每个event有一个不同的参数
 * @return 成功返回OK，失败返回ERROR
 */
void mmStreamEventInform(mmDspId_t dspId, int32_t dspStreamId, mmStreamEvent_e event, void *param);

/**
 * @brief 是否支持指定ID的的媒体设备
 * @return 支持返回TRUE, 不支持返回FALSE
 */
bool_t mmIsSupportedDevId(mmDevId_t devId);

/**
 * @brief 获取指定DSP所支持的IP camera设备的开始id
 * @return 返回所支持的IP camera设备的开始id
 */
mmDevId_t mmDspGetIpCameraStartId(mmDspId_t id);

/**
 * @brief 获取所有支持的媒体设备的数量
 * @return 返回支持的所有媒体设备的数量
 */
status_t mmSupportedDevicesTotalGet();

/**
 * @brief 获取所有支持的通话建立后可选的语音媒体设备的数量
 * @return 返回支持的所有通话建立后可选的语音媒体设备的数量
 */
status_t mmSupportedAudioConnectedDevicesTotalGet();

/**
 * @brief 获取所有支持的通话建立后可选的视频媒体设备的数量
 * @return 返回支持的所有通话建立后可选的视频媒体设备的数量
 */
status_t mmSupportedVideoConnectedDevicesTotalGet();

/**
 * @brief 获取所有支持的通话建立后可选的媒体设备的数量
 * @return 返回支持的所有通话建立后可选的媒体设备的数量
 */
status_t mmSupportedConnectedDevicesTotalGet();

/**
 * @brief 获取所有支持的IP camera的数量
 * @return 返回支持的所有IP camera的数量
 */
status_t mmSupportedIpCameraTotalGet();

/**
 * @brief 获取所有支持的FXS口的数量
 * @return 返回支持的所有FXS口的数量
 */
status_t mmSupportedFxsTotalGet();

/**
 * @brief 获取所有支持的Audio IVR的数量
 * @return 返回支持的所有Audio IVR的数量
 */
status_t mmSupportedAudioIvrTotalGet();

/**
 * @brief 获取所有支持的Video IVR的数量
 * @return 返回支持的所有Video IVR的数量
 */
status_t mmSupportedVideoIvrTotalGet();

/**
 * @brief 获取dsp支持的stream流方向
 * @param devId device的ID
 * @return 返回支持的流方向
 */
mmDirType_e mmDevSupportedDirectionGet(mmDevId_t devId);

/**
 * @brief 获取dev支持的stream流方向
 * @param devId device的ID
 * @return 返回支持的流方向
 */
mmDirType_e mmDevDirectionGet(mmDevId_t devId);

/**
 * @brief 获取dev支持的H265能力
 * @param devId device的ID
 * @return 返回H265的能力集
 */
mmCodecH265_t *mmDevH265CapabilityGet(mmDevId_t devId);

/**
 * @brief 获取dev支持的dsp是否还有能力支持更多的stream，超过dsp能力时则返回FALSE;
 * @param dev device的ID
 * @return TRUE/FALSE
 */
bool_t mmDspHaveMoreCapability(mmDevId_t dev);

/**
 * @brief 获取dev支持的dsp空余的stream资源数量;
 * @param dev device的ID
 * @return 空余stream数量
 */
int32_t mmDspGetAvailableCapability(mmDevId_t dev);

/**
 * @brief 获取dev对应dsp支持的特定类型stream数量;
 * @param dev device的ID
 * @param streamType 媒体类型
 * @return 支持的stream数量
 */
int32_t mmDspGetSupportedStreamNumMax(mmDevId_t dev, mmStreamType_e streamType);

/**
 * @brief 获取dev对应dsp支持的特定类型stream会议成员数量最大值;
 * @param dev device的ID
 * @param streamType 媒体类型
 * @return 支持的会议成员数量最大值
 */
int32_t mmDevSupportedMediaConfMemberTotalGet(mmDevId_t devId, mmStreamType_e streamType);

/**
 * @brief 获取dev对应dsp是否支持rtp检测功能;
 * @param dev mm模块定义的设备ID
 * @return TRUE/FALSE
 */
bool_t mmDevSupportRtpDetectGet(mmDevId_t devId);

/**
 * @brief 通多device ID获取该device的字符串描述
 * @param devId device的ID
 * @param name 用于存放字符串描述的buffer
 * @return 成功返回OK, 否则返回ERROR
 */
status_t mmDeviceNameGetById(mmDevId_t devId, char *name, int32_t bufSize);

status_t mmGroupListeningStart();
status_t mmGroupListeningStop();

/**
 * @brief MM模块提供给上层应用的数据包处理程序注册接口
 * @param streamDir stream的方向
 * @param packetType 数据包类型
 * @monitorCb 待注册的接口
 */
void mmStreamHookAdd(mmListenDirType_e streamDir, mmPacketType_e packetType, mmStreamMonitorCb monitorCb, void *handle);

/**
 * @brief MM模块提供给上层应用的数据包处理程序取消注册接口
 * @param streamDir stream的方向
 * @param packetType 数据包类型
 * @monitorCb 待取消注册的接口
 */
void mmStreamHookDelete(mmListenDirType_e streamDir, mmPacketType_e packetType, mmStreamMonitorCb monitorCb, void *handle);

/**
 * @brief dsp监听stream的处理函数
 * @param streamDir stream的方向
 * @param packetType 数据包类型
 * @param listernInfo 监听到的信息
 */
void mmStreamListen(mmListenDirType_e streamDir, mmPacketType_e packetType, mmListenInfo_t listernInfo);

/**
 * @brief 根据设备id获取所属dsp的id
 * @param devId mm定义的设备id
 * @return -1:设备所属dsp未找到; >=0:设备所属dsp id
 */
mmDspId_t mmDspIdGetByDevId(mmDevId_t devId);

/**
 * @brief 注册所有DSP的处理函数
 * @param  ops DSP注册的处理函数
 * @return 成功返回OK，失败返回ERROR
 */
mmDspId_t mmDspRegister(const mmDspParam_t *param);

/**
 * @brief 取消所有处理函数的注册
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmDspUnRegister(mmDspId_t dspId);

/**
 * @brief 释放mmStreamPlayFileInfo_t资源
 * @playFileInfo mmStreamPlayFileInfo_t 指针
 */
void mmStreamPlayFileInfoFree(mmStreamPlayFileInfo_t *playFileInfo);

/**
 * @brief 配置改变传参给vdsp做出对应参数改变
 * @return 无
 */
void mmDeviceConfigChanged(mmDeviceConfig_t *deviceConfig);

void mmConfigAINoiseReductionTechnologySwitch();

void mmConfigAcousShieldSwitch();


/******************************** Module **************************************/
/**
 * @brief 初始化Media Manager(MM)模块
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmModuleInit();
/**
 * @brief 清除Media Manager(MM)模块
 * @return 成功返回OK，失败返回ERROR
 */
status_t mmModuleUninit();

#ifdef __cplusplus
}
#endif

#endif
