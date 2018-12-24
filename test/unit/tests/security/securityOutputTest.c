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

STATIC char *gCunitOutputLogName = "vsot.cunit.outputTest";

STATIC void cUnitOutputTriggeredBySmsTest()
{
}

STATIC void cUnitOutputTriggeredByDtmfTest()
{
}

STATIC void cUnitOutputTriggeredByInputTest()
{
}

STATIC void cUnitOutputTriggeredByCallStateTest()
{
}

STATIC void cUnitOutputTriggeredByActiveUriTest()
{
}


static CU_TestInfo outputTestCases[] = {
        {"Testing output -- triggered by sms: ", cUnitOutputTriggeredBySmsTest},
        {"Testing output -- triggered by dtmf: ", cUnitOutputTriggeredByDtmfTest},
        {"Testing output -- triggered by input: ", cUnitOutputTriggeredByInputTest},
        {"Testing output -- triggered by call state: ", cUnitOutputTriggeredByCallStateTest},
        {"Testing output -- triggered by active uri: ", cUnitOutputTriggeredByActiveUriTest},  
        CU_TEST_INFO_NULL
};

static int suite_output_init(void) 
{ 
    return 0; 
}

static int suite_output_clean(void)
{ 
    return 0; 
}

static void suite_output_setup(void)
{ 
    return ; 
}

static void suite_output_teardown(void)
{ 
    return ; 
}

CU_SuiteInfo outputTestSuites[] = {
    {"Testing the output module:", suite_output_init, suite_output_clean, suite_output_setup, suite_output_teardown, outputTestCases},
    CU_SUITE_INFO_NULL
};
