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

typedef enum
{
    eAutoTestNotTested = 0,
    eAutoTestSuccess,
    eAutoTestBusy,
    eAutoTestInterrupt,
    eAutoTestFailure,
}autoTestResult_e;

typedef status_t (*autoTestReportPtr)(void *param, bool_t complete, autoTestResult_e result);

typedef struct
{
    autoTestReportPtr reportFunc;
    void *param;
}autoTestReportInfo_t;

typedef struct
{
    autoTestType_e type;
    bool_t needRetest;
    autoTestReportInfo_t reportInfo;
}autoTestInfo_t;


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
extern status_t autoTestRetest(autoTestInfo_t *info);
extern status_t autoTestInit(autoTestExecutePtr cb);
extern void autoTestUninit(void);

#ifdef __cplusplus
}
#endif

#endif

