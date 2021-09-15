#ifndef _AUTO_TEST_API_H_
#define _AUTO_TEST_API_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "coreBaseTypes.h"
#include "osaSem.h"

#define AUTO_TEST_RESULT_EVENT "AUTO_TEST_RESULT_EVENT"
#define AUTO_TEST_ECHO_CTI_VARIABLE_NAME "echo_test_status"
#define AUTO_TEST_ECHO_PUSH_XML_EXECUTE_CMD "echo_test"

typedef enum
{
    eAutoTestCmdStart = 0,
    eAutoTestCmdStop,
}autoTestCmd_e;

typedef enum
{
    eAutoTestTypeEcho = 0,
}autoTestType_e;

typedef struct
{
    autoTestType_e type;
    SEM_ID synSem;
}autoTestInfo_t;

typedef enum
{
    eAutoTestNotTested = 0,
    eAutoTestSuccess,
    eAutoTestBusy,
    eAutoTestInterrupt,
    eAutoTestFailure,
}autoTestResult_e;

typedef struct
{
    autoTestType_e type;
    autoTestResult_e result;
}autoTestResultEvent_t;

typedef status_t (*autoTestExecutePtr)(autoTestCmd_e cmd, autoTestInfo_t *info);

extern const char *autoTestType2String(autoTestType_e type);
extern const char *autoTestResult2String(autoTestResult_e result);
extern status_t autoTestStart(autoTestInfo_t *info);
extern status_t autoTestStop(autoTestInfo_t *info);
extern status_t autoTestComplete(autoTestInfo_t *info, autoTestResult_e result);
extern status_t autoTestInit(autoTestExecutePtr cb);
extern void autoTestUninit(void);

#ifdef __cplusplus
}
#endif

#endif

