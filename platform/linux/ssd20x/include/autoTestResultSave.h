#ifndef _AUTO_TEST_RESULT_SAVE_H_
#define _AUTO_TEST_RESULT_SAVE_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "coreBaseTypes.h"
#include "autoTestApi.h"

#define AUTOTEST_MODULE_HEAD    "<AUTOTEST CONFIG MODULE>" 
#define AUTOTEST_ECHO_RESULT    "Auto Test Echo Result  :" 
#define AUTOTEST_MODULE_ALIAS   "autoTest"

status_t autoTestResultInit(void);
status_t autoTestResultSave(autoTestType_e type, autoTestResult_e result);
autoTestResult_e autoTestResultGet(autoTestType_e type);


#ifdef __cplusplus
}
#endif

#endif

