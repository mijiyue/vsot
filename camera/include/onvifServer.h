/**
 * @file onvifServer.h
 * @brief onvif 模块相关接口定义
 * @author Candy 2019-08-28
 */

#ifndef _ONVIF_SERVER_H_
#define _ONVIF_SERVER_H_

#include "coreBaseTypes.h"
#include "ulist.h"
#include "logApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define ONVIF_UUID_LEN  (128)
#define ONVIF_INFO_LENGTH (128)
#define ONVIF_CLIENT_TIMEOUT (5)

#define ONVIF_USERINFO_LEN   40
#define ONVIF_SCOPES_LEN  1024
#define ONVIF_TOKEN_LEN 64
#define ONVIF_STREAM_URI_LEN   128
#define ONVIF_ENDPOINT_LEN  128
#define ONVIF_IP_LEN  64
#define ONVIF_FILE_PATH_LEN 128
#define ONVIF_FILE_CONTENCT_LEN 256

#define ONVIF_SERVER_PORT  8181
#define ONVIF_SERVER_CONN_MAX  10

#define ONVIF_RESOLUTION_MAX  20

#ifndef ONVIF_DEBUG
#define onvifLog(fmt, ...)   logInfo("onvif", "%d:%s "fmt, __LINE__, __FUNCTION__, ##__VA_ARGS__)
#else
#define onvifLog(fmt, ...)
#endif

/**
 * @brief onvif探测发现设备获取到的相关信息
 */
typedef struct
{
    char user[ONVIF_USERINFO_LEN]; /*设备的访问账号*/
    char pwd[ONVIF_USERINFO_LEN];  /*设备的访问密码*/
    char endpoint[ONVIF_ENDPOINT_LEN]; /*设备的访问地址，后面对设备的操作都是通过此地址，如:http://172.16.50.238:8899/onvif/device_service*/
    char epAddress[ONVIF_ENDPOINT_LEN];
    char scopes[ONVIF_SCOPES_LEN];
    char ip[ONVIF_IP_LEN];
    char analyticsAddr[ONVIF_ENDPOINT_LEN];
    char mediaAddr[ONVIF_ENDPOINT_LEN];
    char eventAddr[ONVIF_ENDPOINT_LEN];
    char deviceAddr[ONVIF_ENDPOINT_LEN];
    char imagingAddr[ONVIF_ENDPOINT_LEN];
    char ptzAddr[ONVIF_ENDPOINT_LEN];
    
}onvifProbeInfo_t;

typedef enum
{
    ONVIF_NET_DHCP = 0,   /*通过DHCP设置*/
    ONVIF_NET_MANUAL = 1, /*手动设置*/ 
        
}onvifNetMode_e;

typedef struct
{
    int32_t enable;        /*是否启用*/
    onvifNetMode_e mode;    /*设置模式，DHCP, 手动, ...*/
    int32_t PrefixLength;        /*子网掩码*/
    char address[ONVIF_IP_LEN];  /*IP 地址*/
    
}onvifNetInfo_t;

/**
 * @brief 获取网络相关的信息
 */
typedef struct
{
    int32_t mtu;
    char token[ONVIF_TOKEN_LEN];
    char name[ONVIF_TOKEN_LEN]; /*网口的名字，比如:eth0*/
    char mac[ONVIF_IP_LEN];     /*mac地址*/
    onvifNetInfo_t ipv4;
    onvifNetInfo_t ipv6;
    
}onvifInterfaceInfo_t;


typedef enum
{
    ONVIF_CODEC_JPEG = 0,
    ONVIF_CODEC_MPEG4 = 1,
    ONVIF_CODEC_H264 = 2,
        
}onvifCodecType_e;

typedef enum
{
    ONVIF_H264_BASELINE = 0, /*BaseLine*/
    ONVIF_H264_MAIN = 1,     /*Main*/
    ONVIF_H264_EXTENDED = 2, /*Extended*/
    ONVIF_H264_HIGH = 3,     /*High*/

    ONVIF_H264_PROFILE_MAX,
    
}onvifH264Profile_e;

typedef enum
{
    ONVIF_MPEG4_SP = 0,   /*SP*/
    ONVIF_MPEG4_ASP = 1,  /*ASP*/
    
}onvifMpeg4Profile_e;

/**
 * @brief 获取视频解码相关的信息
 */
typedef struct
{
    char token[ONVIF_TOKEN_LEN];
    char name[ONVIF_TOKEN_LEN];
    onvifCodecType_e encoding; /*编码类型*/
    int32_t resolutionHeight;  /*分辨率高度*/
    int32_t resolutionWidth;   /*分辨率宽度*/
    int32_t quality;
    int32_t frameRateLimit;    /*帧速率*/
    int32_t bitrateLimit;      /*码率*/
    int32_t encodingInterval;  /**/
    int32_t govLength;
    int32_t profile; /*根据encoding获取不同的枚举类型，onvifH264Profile_e，onvifMpeg4Profile_e*/
    int32_t useCount;
    
}onvifVideoEncoderInfo_t;

typedef struct
{
    int32_t govLengthRangeMin;
    int32_t govLengthRangeMax;
    int32_t frameRateRangeMin;
    int32_t frameRateRangeMax;
    int32_t encodingIntervalMin;
    int32_t encodingIntervalMax;
    int32_t sizeProfile; /*profiles 数组的大小*/
    int32_t profiles[ONVIF_H264_PROFILE_MAX];
    int32_t sizeResolution;  /*resolutions数组的大小*/
    char resolutions[ONVIF_RESOLUTION_MAX][ONVIF_RESOLUTION_MAX];

}onvifCodecOptions_t;

typedef struct
{
    int32_t qualityRangeMin;
    int32_t qualityRangeMax;
    onvifCodecOptions_t h264;
    onvifCodecOptions_t jpeg;
    onvifCodecOptions_t mpeg4;

}onvifVideoEncoderOptions_t;

typedef struct
{
    char name[ONVIF_TOKEN_LEN];
    char token[ONVIF_TOKEN_LEN];
    char sourceToken[ONVIF_TOKEN_LEN];
    //char ViewMode[ONVIF_TOKEN_LEN];
    int32_t useCount;
    int32_t boundX;
    int32_t boundY;
    int32_t boundW;
    int32_t boundH;
    
}onvifVideoSourceInfo_t;

/**
 * @brief 获取streamURI相关的信息
 */
typedef struct
{
    char uri[ONVIF_STREAM_URI_LEN];
    
}onvifStreamUriInfo_t;

/**
 * @brief 获取profiles相关信息
 */
typedef struct
{
    char name[ONVIF_TOKEN_LEN];
    char token[ONVIF_TOKEN_LEN];
    onvifVideoEncoderInfo_t videoEncoder;
    onvifVideoSourceInfo_t videoSource;
    onvifStreamUriInfo_t streamUri;
    onvifVideoEncoderOptions_t videoOptions;
    
}onvifProfilesInfo_t;

/**
 * @brief 设备的时间相关的属性
 */
typedef struct
{
    char PT[12]; /*时区*/
    
}onvifDateTimeInfo_t;

typedef enum
{
    ONVIF_OSD_TYPE_TEXT = 0,
    ONVIF_OSD_TYPE_IMAGE = 1,
    ONVIF_OSD_TYPE_EXTENDED = 2,
    
}onvifOsdType_e;

/*
    dateFormat:
    
    M/d/yyyy[3/6/2013]
    MM/dd/yyyy[03/06/2013]
    dd/MM/yyyy[06/03/2013]
    yyyy/MM/dd[2013/03/06]
    yyyy-MM-dd[2013-06-03]
    dddd, MMMM dd, yyyy [Wednesday, March 06, 2013]
    MMMM dd, yyyy[March 06,2013]
    dd MMMM, yyyy[06 March,2013]

    timeFormat:
    
    h:mm:ss tt [2:14:21 PM]
    hh:mm:ss tt [02:14:21 PM]
    H:mm:ss  [14:14:21]
    HH:mm:ss [14:14:21]
 */

typedef struct
{
    int32_t transparent; /*透明度*/
    float x;
    float y;
    float z;
    
}onvifColor;

typedef struct
{
    int32_t isPersistentText;  /*默认是TRUE，如果是FALSE，则重启后丢失*/
    int32_t fontSize;
    onvifColor fontColor;  /*字体颜色*/
    onvifColor backgroundColor; /*背景颜色*/
    char type[ONVIF_TOKEN_LEN];  /*Plain, Date, Time, DateAndTime*/
    char dateFormat[ONVIF_TOKEN_LEN];
    char timeFormat[ONVIF_TOKEN_LEN];
    char plainText[ONVIF_FILE_PATH_LEN]; /*文本内容*/
    
}onvifOsdTextAttr_t;

typedef struct
{
    char token[ONVIF_TOKEN_LEN];
    char position[ONVIF_TOKEN_LEN]; /*UpperLeft, UpperRight, LowerLeft, LowerRight, Custom*/
    onvifOsdType_e type;
    float posX;
    float posy;
    onvifOsdTextAttr_t TextString;  /*如果是Text类型，用此结构体表示相关属性*/
    char ImgPath[ONVIF_FILE_PATH_LEN];  /*如果是Image类型， 此变量表示image的路径*/
    
}onvifOSDInfo_t;

typedef enum
{
    ONVIF_DATE_TIME_TYPE_MANUAL = 0,
    ONVIF_DATE_TIME_TYPE_NTP,
}onvifDateTimeType_e;

typedef ulist_t* (*onvifGetProfilesCb)();
typedef status_t (*onvifGetStreamUriCb)(char *uri, int32_t streamId);
typedef status_t (*onvifGetProbeInfoCb)(onvifProbeInfo_t *probeInfo);
typedef status_t (*onvifGetInterfaceInfoCb)(onvifInterfaceInfo_t *info);
typedef status_t (*onvifGetTimeZoneCb)(char *tz, int32_t tzLen);
typedef onvifDateTimeType_e (*onvifGetDateTimeTypeCb)(void);
typedef bool_t (*onvifGetDaylightSavingsCb)(void);

status_t onvifGetProfilesCbRegister(onvifGetProfilesCb func);
status_t onvifGetStreamUriCbRegister(onvifGetStreamUriCb func);
status_t onvifGetProbeInfoCbRegister(onvifGetProbeInfoCb func);
status_t onvifGetInterfacesInfoCbRegister(onvifGetInterfaceInfoCb func);
status_t onvifGetTimeZoneCbRegister(onvifGetTimeZoneCb func);
status_t onvifGetDateTimeTypeCbRegister(onvifGetDateTimeTypeCb func);
status_t onvifGetDaylightSavingsCbRegister(onvifGetDaylightSavingsCb func);

/**
 * @brief 扫描局域网中的 IP Camera
 * @param timeOut 探测超时时间
 * @param eth 指定在哪一个网口扫描，默认WAN口。传网口的IP地址即可
 * @return 返回扫描到的 onvifProbeInfo_t List
 */
ulist_t *onvifClientProbeStart(int32_t timeOut, char *eth);

status_t onvifClientGetStreamUriInfo(onvifProbeInfo_t *probeInfo, onvifProfilesInfo_t *profiles);
status_t onvifClientGetVideoEncoderOptionInfo(onvifProbeInfo_t *probeInfo, onvifProfilesInfo_t *profiles);
status_t onvifClientGetVideoEncoderConfigsInfo(onvifProbeInfo_t *probeInfo, onvifProfilesInfo_t *profiles);
ulist_t *onvifClientGetProfiesInfo(onvifProbeInfo_t *probeInfo);
status_t onvifClientGetCapabilitiesInfo(onvifProbeInfo_t *probeInfo);


status_t onvifServerModuleInit();
status_t onvifServerModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif
