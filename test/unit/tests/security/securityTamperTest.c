#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#ifdef __LINUX_OS__
#include <sys/sysinfo.h>
#endif
#include "CUnit.h"

#include "coreBaseTypes.h"
#include "uEvent.h"
#include "configApi.h"
#include "amApi.h"
#include "cfmApi.h"
#include "nmApi.h"
#include "osaTask.h"
#include "uString.h"

#include "securityApi.h"
#include "imDeviceApi.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "securityTest.h"

STATIC char *gCunitTamperLogName = "vsot.cunit.tamperTest";
STATIC char gSendMessage[128];
STATIC char gTamperTriggerMessage[128];
STATIC int32_t gTamperState = 1;
STATIC int32_t gTamperLine = 0;
STATIC int32_t gSendLine = 0;
STATIC char gSendAddr[40];
STATIC char gTriggerAddr[40];

void amSmsPlainRecvCallBackRegister(const char *name, amSmsRecvFunc CallBack)
{
}

STATIC status_t cUnitTamperTriggerSmsGenerate(int32_t line, char*serverAddr, char *triggerCode, char *descption)
{
    struct in_addr addr;
    char macStr[40];
    char ipStr[40];

    gTamperLine = line;

    memset(gTriggerAddr, 0, sizeof(gTriggerAddr));
    snprintf(gTriggerAddr, sizeof(gTriggerAddr), "%s", serverAddr);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, 
        CONFIG_VSOT_TAMPER_ALARM, triggerCode);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", 
        CONFIG_VSOT_SECURITY_ALARM_SERVER, gTriggerAddr);

    configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", 
        CONFIG_VSOT_SYSINFO_DESCRIPTION, descption);

    configApply();
    
    memset(ipStr, 0, sizeof(ipStr));
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveIp(NULL);
    snprintf(ipStr, sizeof(ipStr), "%s", inet_ntoa(addr));

    memset(macStr, 0, sizeof(macStr));
    nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITH_COLON);
    
    memset(gTamperTriggerMessage, 0, sizeof(gTamperTriggerMessage));
    snprintf(gTamperTriggerMessage, sizeof(gTamperTriggerMessage), "%s:Description=%s;SIP User=;Mac=%s;IP=%s", 
            triggerCode, descption, macStr, ipStr);
    
    return OK;
    
}

status_t amSendSms(int32_t line, char *number, char *content, int32_t id)
{
    memset(gSendAddr, 0, sizeof(gSendAddr));
    uStrSafeCopy(gSendAddr, sizeof(gSendAddr), number);
    memset(gSendMessage, 0, sizeof(gSendMessage));
    uStrSafeCopy(gSendMessage, sizeof(gSendMessage), content);

    gSendLine = line;

    return OK;
}

int32_t cfmFirstVaildLineGet()
{
    return gTamperLine;
}

status_t cfmLineConfigGetRegisterUser(int32_t line, char *value)
{
    return OK;
}

STATIC void cUnitTamperEnableConfigTest()
{
}

STATIC void cUnitTamperSendSmsTest()
{
    char *triggerCode = "ALERT";
    char *descption =  "TEST PHONE";
    char *addr = "172.16.50.30";
    int32_t line = 0;

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE, "1");

    cUnitTamperTriggerSmsGenerate(line, addr, triggerCode, descption);
    
    imDeviceTamperStatusNotify(IM_TAMPER_STATE_ON);

    taskDelay(20);

    CU_ASSERT_EQUAL(gSendLine, gTamperLine);
    CU_ASSERT_STRING_EQUAL(gSendAddr, gTriggerAddr);
    CU_ASSERT_STRING_EQUAL(gSendMessage, gTamperTriggerMessage);
    
}

STATIC int32_t cUnitTamperTriggeredProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    int32_t *ptrState = NULL;
    
    ptrState = (int32_t *)eventParam;
    if (NULL == ptrState)
    {
        return -1;
    }
    
    CU_ASSERT_EQUAL(*ptrState, gTamperState);
}

STATIC void cUnitTamperResetInformedTest()
{
}

static CU_TestInfo tamperTestCases[] = {
        {"Testing tamper -- config enable: ", cUnitTamperEnableConfigTest},
        {"Testing tamper -- trigger to send sms :", cUnitTamperSendSmsTest},
        {"Testing tamper -- reset informed :", cUnitTamperResetInformedTest},   
        CU_TEST_INFO_NULL
};

static int suite_tamper_init(void) 
{
    storageModuleInit();
    sdevFsRegister("/", "./");

    configModuleInit();
    sysInfoModuleInit();
    configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER, "1");
    configApply();
    uEventCare(IM_SECURITY_TAMPER_TRIGGER, (EVENTPROCESS)cUnitTamperTriggeredProcess, NULL);
    securityModuleInit();
    uEventRaise("VCORE_START_EVENT", NULL, 0);
    
    return 0; 
}

static int suite_tamper_clean(void)
{ 
    return 0; 
}

static void suite_tamper_setup(void)
{ 
    return ; 
}

static void suite_tamper_teardown(void)
{ 
    return ; 
}

CU_SuiteInfo tamperTestSuites[] = {
    {"Testing the tamper module:", suite_tamper_init, suite_tamper_clean, suite_tamper_setup, suite_tamper_teardown, tamperTestCases},
    CU_SUITE_INFO_NULL
};

