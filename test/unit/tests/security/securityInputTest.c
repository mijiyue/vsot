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

STATIC char *gCunitInputLogName = "vsot.cunit.inputTest";

STATIC void cUnitInputSendSmsTest()
{
}

STATIC void cUnitInputSendActionUrlTest()
{
}

STATIC void cUnitInputSimulateDsskeyTest()
{
}

STATIC void cUnitInputResetInformedTest()
{
}


static CU_TestInfo inputTestCases[] = {
        {"Testing input -- trigger to send sms: ", cUnitInputSendSmsTest},
        {"Testing input -- trigger to send action url: ", cUnitInputSendActionUrlTest},
        {"Testing input -- trigger to simulate dsskey: ", cUnitInputSimulateDsskeyTest},
        {"Testing input -- reset informed: ", cUnitInputResetInformedTest},
        CU_TEST_INFO_NULL
};

static int suite_input_init(void) 
{ 
    return 0; 
}

static int suite_input_clean(void)
{ 
    return 0; 
}

static void suite_input_setup(void)
{ 
    return ; 
}

static void suite_input_teardown(void)
{ 
    return ; 
}


CU_SuiteInfo inputTestSuites[] = {
    {"Testing the input module:", suite_input_init, suite_input_clean, suite_input_setup, suite_input_teardown, inputTestCases},

    CU_SUITE_INFO_NULL
};
