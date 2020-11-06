#ifndef __IPC_USR_API_H__
#define __IPC_USR_API_H__

#define IPC_USR_NAME_LEN     50
#define IPC_USR_PWD_LEN      50
#define IPC_USR_ENC_PWD_LEN  80
#define IPC_SESSION_ID_LEN   200
#define IPC_USR_GROUP_LEN    60
#define IPC_USR_COMM_LEN     50
#define IPC_USR_OSD_TITLE_LEN 64
#define MAX_RTSP_URL_LEN     512

typedef struct {
    char username[IPC_USR_NAME_LEN];
    char password[IPC_USR_PWD_LEN];
}tUsrAuthIn; 

typedef struct {
    char sessionId[IPC_SESSION_ID_LEN];
    char usrGroup[IPC_USR_GROUP_LEN];   
}tUsrAuthOut;      

typedef struct {
    char resolution[IPC_USR_COMM_LEN];
    char encodeFmt[IPC_USR_COMM_LEN];
    char bitRateCtrl[IPC_USR_COMM_LEN];
    int initquant;
    int bitRate;
    int frameRate;
    int enable;
    int quality;
}tIpcVideoEnc;

typedef struct {
    int encProfile;
    tIpcVideoEnc firVideoEnc;
    tIpcVideoEnc secVideoEnc;
}tUsrVideoEnc;

typedef struct {
    char ip[IPC_USR_COMM_LEN];
    int port;
    char mac[IPC_USR_COMM_LEN];
    char version[IPC_USR_COMM_LEN];
}tUsrDevChan;

typedef struct {
    tUsrDevChan src;
    tUsrDevChan dst;
}tUsrSchChan;

typedef struct {
    int whiteBalance;
    int hFlip;
    int vFlip;
    int ircutMode;
    int dnStatus;    /*0 day 1 night*/
    int ircutSwap;
    int ircutDNMode;
    int antiFlicker;
    int DNCThres;       /*ircut Day Night mode Change Threshold*/
    int BLComp;         /*BackLight Compensation*/
    int autoFillSensi;  /*auto fill sensitivity*/
    int elecLevel;
    int dwdrEnable;
    int dwdrUpperLimit;
}tUsrVideoCap;

typedef struct {
    int enable;
    int streamNum;
    int mainStreamNum;
    int subStreamNum;
    int callDefaultStream;    /*sip 呼叫默认使用的码流  VIDEO_MAIN_STREAM or VIDEO_SUB_STREAM1*/
}tUsrStremLimit;

typedef struct {
    char serialNum[IPC_USR_COMM_LEN];
    char macAddr[IPC_USR_COMM_LEN];
    int  netWorkMode;
    char ipAddr[IPC_USR_COMM_LEN];
    char mask[IPC_USR_COMM_LEN];
    char gateWay[IPC_USR_COMM_LEN];
    char dns1[IPC_USR_COMM_LEN];
    char dns2[IPC_USR_COMM_LEN];
}tUsrDevNetConf;

typedef struct {
    int timeEnable;
    int titleEnable;
    char titleCode[IPC_USR_OSD_TITLE_LEN];
}tUsrOSD;

typedef struct {
    unsigned char encodeBlend;
    unsigned char previewBlend;
    char backcolor[IPC_USR_COMM_LEN];
    char frontColor[IPC_USR_COMM_LEN];
    int  relativePos[4];
}widgetBlock;

#define coversMaxNum    8

typedef struct {
    char channelTitle[IPC_USR_COMM_LEN];
    char channelSeriaNo[IPC_USR_COMM_LEN];
    widgetBlock channelAttribute;
    unsigned char coversNum;
    widgetBlock coversAttribute[coversMaxNum];
    widgetBlock timeAttribute;
}tUsrVideoWidget;

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
}tUsrTime;

#define DAYS_PER_WEEK   7
#define OPTIONS_PER_DAY 6

typedef struct {
    char mask[DAYS_PER_WEEK][OPTIONS_PER_DAY][IPC_USR_COMM_LEN];
    int packetLength;
    int preRecord;
    char recordMode[IPC_USR_COMM_LEN];
    int redundancy;
    char timeSection[DAYS_PER_WEEK][OPTIONS_PER_DAY][IPC_USR_COMM_LEN];
}tUsrRecord;

typedef struct {
    int autoDeleteFilesDays;
    char autoRebootDay[IPC_USR_COMM_LEN];
    int autoRebootHour;
}tUsrAutoMaintain;

typedef struct {
    int autoCheck;
    int autoUpgradeImp;
    int enable;
    int ignoreAllVersion;
    char ignoreCurTime[IPC_USR_COMM_LEN];
    int ignoreCurVersion;
    int justImpVersion;
    char serverAddr[IPC_USR_COMM_LEN];
    int serverPort;
}tUsrOnlineUpgrade;

typedef enum {
    BASE_LINE = 0,
    MAIN_PROFILE,
    HIGH_PROFILE,
    MAX_PROFILE,
}eUsrProfileType;

typedef struct {
    char dvrMac[IPC_USR_COMM_LEN];
    int encryptType;
    char gateWay[IPC_USR_COMM_LEN];
    char hostIP[IPC_USR_COMM_LEN];
    char hostName[IPC_USR_COMM_LEN];
    int httpPort;
    char mac[IPC_USR_COMM_LEN];
    int maxBps;
    int monMode;
    int sslPort;
    char submask[IPC_USR_COMM_LEN];
    int tcpMaxConn;
    int tcpPort;
    int transferPlan;
    int udpPort;
    int useHSDownload;
    char userName[IPC_USR_COMM_LEN];
    char passWord[IPC_USR_COMM_LEN];
    char version[IPC_USR_COMM_LEN];
}tUsrNetComm_XM;

typedef enum {
    MIN_USR_CMD_TYPE = -1,
    USR_CMD_ASS_CHAN_INIT,
    USR_CMD_SEAR_CHAN_INIT,
    USR_CMD_SEARCH,
    USR_CMD_SEARCH_SET_IP,
    USR_CMD_DEV_SEARCH,
    USR_CMD_LOGIN,
    USR_CMD_LOGOUT,
    USR_CMD_VEDIO_ENC_SET,
    USR_CMD_VEDIO_ENC_GET,
    USR_CMD_VEDIO_CAP_SET,
    USR_CMD_VEDIO_CAP_GET,
    USR_CMD_VEDIO_CAP_DNMODE_SET,
    USR_CMD_OSD_GET,
    USR_CMD_OSD_SET,
    USR_CMD_DEV_NET_CONF_SET,
    USR_CMD_DEV_NET_CONF_GET,
    USR_CMD_MEDIA_STREAM_SET,
    USR_CMD_MEDIA_STREAM_GET,
    USR_CMD_TIME_SET,
    USR_CMD_REBOOT,
    USR_CMD_RECORD_GET,
    USR_CMD_RECORD_SET,
    USR_CMD_AUTO_MAINTAIN_GET,
    USR_CMD_AUTO_MAINTAIN_SET,
    USR_CMD_ONLINE_UPGRADE_GET,
    USR_CMD_ONLINE_UPGRADE_SET,
    USR_CMD_RESET,
    MAX_USR_CMD_TYPE
}eUsrCmd;

typedef enum {
    USR_MSG_ERROR = -1,
    USR_MSG_OK,
    USR_PARAM_ERROR,
    USR_ASS_INIT_ERROR,
    USR_SEAR_INIT_ERROR,
    USR_AUTH_ERROR,
    USR_TIME_OUT
}eUsrRetCode;

typedef enum {
    VIDEO_NONE_STREAM,
    VIDEO_MAIN_STREAM = 1,
    VIDEO_SUB_STREAM1,
    MAX_VIDEO_STREAM_ID
}eVideoStreamID;

typedef struct {

    char server[MAX_RTSP_URL_LEN];/*抓拍上传的服务器*/
    int channel;
    int inputTrg;                    /*输入口触发 1、2、11(all) */
    int outputTrg;                   /*输出口触发 1、2、11(all) */
    char callStateTrg[MAX_RTSP_URL_LEN];  /*通话状态触发*/
}tSnapshot; 


int ipcUsrAssChannelInit(char * assIp, int assPort);
int ipcUsrSearChannelInit(char * srcIp, int srcPort, char * dstIp, int dstPort);
int ipcUsrLogin(void * tParamIn, void * tParamOut, int msTimeout);
int ipcUsrLogout(int msTimeout);
int ipcUsrVideoEncSet(void * videoParam, int msTimeout);
int ipcUsrVideoEncGet(void * videoParam, int msTimeout);
int ipcUsrVideoIpcpSet(void * ipcpParam, int msTimeout);
int ipcUsrVideoIpcpGet(void * ipcpParam, int msTimeout);
int ipcUsrSearchDevSetNetConf(void * capParam);
int ipcUsrSearchDevGetNetConf(void * capParam);
int ipcUsrVideoCapDNModeSet(void * capParam, int msTimeout);
int ipcUsrOSDSet(void * videoParam, int msTimeout);
int ipcUsrMediaStreamSet(void* param, int msTimeout);
int ipcUsrMediaStreamGet(void * param, int msTimeout);
int ipcUsrTimeSet(void* param, int msTimeout);
int ipcUsrReboot(int msTimeout);
int ipcUsrRecordDisable();
int ipcUsrAutoMaintainDisable();
int ipcUsrOnlineUpgradeDisable();

#endif


