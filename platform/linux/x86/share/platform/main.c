#include "dsskeyApi.h"
#include "mcastApi.h"
#include "sipApi.h"
#include "mmDummyDevApi.h"
#include "recordApi.h"

#include "wsServer.h"
#include "console.h"
#include "mmiApi.h"
#include "romfsApi.h"
#include "vcoreReboot.h"
#include "puiApi.h"
#include "ipCameraLocalMma.h"
#include "vRpcApi.h"
#include "initApi.h"
#include "nmApi.h"
#include "dmApi.h"
#include "cttInit.h"

#ifndef ANDROID
#include "caApi.h"
#include "sdevDbEmb.h"
#include "sdevDbLdap.h"
#endif
#include "sdevDbXmlNetCtt.h"
#include "sdevBwApi.h"
#include "pfmBwConfig.h"

#include "sdevFsApi.h"
#include "storageApi.h"
#include "uTimer.h"
#include "logApi.h"
#include "osaTask.h"
#include "coreBaseTypes.h"

#include <getopt.h>  
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SYS_REBOOT_CHECK_FILE   "/tmp/needReboot"

extern char *optarg;  

extern void consoleInit();
extern int consoleTestSearchInit();

static void sysUninit();
static void sysReboot(vcoreRebootType_e type);

void help(char *name)
{
    printf("Usage: %s [options]\n", name);
    printf("      Run %s.\n", name);
    printf("\n");
    printf("Options:\n");
    printf("  -h, --help            Print this help.\n");
    printf("\n");
}

void storageInit()
{
    storageModuleInit();
    cttInit();
    sdevFsRegister("/", "./");
    
    /*etc/default*/
    sdevFsRegister(SDEV_ETC_DEFAULT_NAME, "./etc/default");
    sdevFsFilePathSet(SDEV_ETC_DEFAULT_NAME, ".wav", "./etc/default/ring");
    
    /*etc/user*/
    sdevFsRegister(SDEV_ETC_USER_NAME, "./etc/user");
    sdevFsFilePathSet(SDEV_ETC_USER_NAME, ".wav", "./etc/user/ring");

    /*http get临时目录，不加这个会影响actionUrl功能*/
    //sdevFsRegister(SDEV_HTTP_TMP_NAME, ".");
    
    #ifndef ANDROID
    sdevCmdRegister();
    sdevDbEmbCreate();
    sdevldapPhoneBookCreate((ldapPhoneBookGetInfoPtr)getLdapPhoneBookInfo);
    #endif
    sdevNetPhoneBookCreate((netPhoneBookGetInfoPtr)getXmlNetPhoneBookInfo);
    sdevBwCallLogCreate((sdevBwConfInfoGetPtr)pfmBwCallLogConfigInfoGet);
    sdevBwDirectoryCreate((sdevBwConfInfoGetPtr)pfmBwDirectoryConfigInfoGet);
}

void user_sysinit(void)
{       
    vcoreRebootCbSet_t rebootCbSet;

    memset(&rebootCbSet, 0, sizeof(vcoreRebootCbSet_t));
    storageInit();

    vcoreInit();

    nmModuleInit();
    tmModuleInit();
    mmDummyDevInit();    
    
    sipModuleInit();
    gb28181Init();
    mcastInit();
    onvifAdaptorInit();
    rtspProtocolInit();
    certManagerInit(NULL);
    cstaInit();
    
    #ifndef ANDROID
    caModuleInit();
    #endif
    dsskeyModuleInit();

    /* 初始化并启动rapidcontrol */
    mountFlashFile("1.mmiset", 0);
    mmiModuleInit(2, 0);

    rtspClientInit();
    #ifndef ANDROID
    ipCameraLocalMmaInit();
    ipCameraRemoteMmaInit();
    #endif
    
    tr069ManagerInit();
    
    ncInit();
    ncInstanceInit();
    vShellInit();

    firmwareCheckModuleInit();

    vRpcModuleInit(0);

    recordModuleInit();
    recordAdaptorInit();

    hotspotAdaptorInit();

    configSave();
    #if 0 //ndef ANDROID
    consoleTestSearchInit();
    #endif

    #if 0 //ndef ANDROID
    //在单独线程里起websocket-console服务端
    taskSpawn("websocket-console", 120, 0, 10240, (FUNCPTR)wsServerInit, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    
    //本地shell，等待从console输入命令执行
    //consoleInit();
    taskSpawn("console", 120, 0, 10240, (FUNCPTR)consoleInit, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    #endif

    rebootCbSet.productUninitFunc = sysUninit;
    rebootCbSet.productRebootFunc = sysReboot;
    vcoreRebootRegister(&rebootCbSet);
    
    puiModuleInit();
    
    #ifndef ANDROID
    uiModuleInit();
    #endif

    configCompatibleProcess();
    
    uEventRaise("VCORE_START_EVENT", NULL, 0);

    {
        struct in_addr addr;
        char ip[32];

        memset(ip, 0, sizeof(ip));
        addr.s_addr = nmGetActiveIp(NULL);
        inet_ntop(AF_INET, &addr, ip, sizeof(ip));
        uEventRaise(NM_EVENT_NET_CONNECTED, ip, sizeof(ip));

        dmEthLinkNotifyProcess(DM_ETH_LINK_CONNECTED);
    }
}

/**
 * @brief 30000表示30秒检查一次，这个值需要产品自定义
 * 值越大，定时器精度越低
 */
#define TIMER_CHECK_INTERVAL 30000

void user_syskill()
{  
    uint32_t time_ret = 0;
    struct timeval t1, t2;
    int32_t count = 0;

    gettimeofday(&t1, NULL);
    while(1)
    {
        usleep(50*1000);
        gettimeofday(&t2, NULL);
        time_ret = uTimerAdjust(t1, t2);
        gettimeofday(&t1, NULL);
        
        uTimerRun(time_ret);

        count += time_ret;
        if (count>=TIMER_CHECK_INTERVAL) 
        {
            checktimeoutCb(count);
            count = 0;
        }
    }
}

int main( int argc, char *argv[] )
{
    int opt;  
    int option_index = 0;  
    char *optstring = "h";  
    static struct option long_options[] = {  
        {"help",   no_argument,       NULL, 'h'},  
        {0, 0, 0, 0}  
    };  

    while ( (opt = getopt_long(argc, argv, optstring, long_options, &option_index)) != -1)  
    {  
        switch (opt){
            case 'h':
                help(argv[0]);
                goto out;
            default:
                break;
        }

    } 
    logInfo("Main Thread", "----Platform Console----\n");


    main_v2lin();

out:    
    return 0;
}

static void sysUninit()
{
    logInfo("Main Thread", "System uninit!\n");
    //configSave();
    
    #ifndef ANDROID
    uiModuleUnInit();
    #endif
    
    puiModuleUnInit();
    
    dsskeyModuleUnInit();

    #ifndef ANDROID
    caModuleUnInit();
    #endif

    rtspProtocolUninit();
    sipModuleUninit();
    #ifndef ANDROID
    vShellUninit();
    ncInstanceUninit();
    ncUninit();
    #endif
    vcoreUnInit();

    #ifndef ANDROID
    recordAdaptorUninit();
    recordModuleUninit();
    #endif
}

static void sysReboot(vcoreRebootType_e type)
{
    int32_t retryTimes = 0;
    char cmd[64];
    int32_t ret;

    logInfo("Main Thread", "System will reboot!\n");
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "touch %s", SYS_REBOOT_CHECK_FILE);

    do
    {
        ret = system(cmd);
        if (0 == access(SYS_REBOOT_CHECK_FILE, F_OK))
        {
            break;
        }

        retryTimes++;
    }while (retryTimes < 3);

    if (retryTimes >= 3)
    {
        logWarn("Main Thread", "Reboot check file create failed!\n");
    }

    exit(0);
}

