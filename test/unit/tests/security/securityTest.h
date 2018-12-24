#ifndef _SECURITY_TEST_H_
#define _SECURITY_TEST_H_

#ifdef __cplusplus
extern "C" {
#endif

extern CU_SuiteInfo tamperTestSuites[];
extern CU_SuiteInfo inputTestSuites[];
extern CU_SuiteInfo outputTestSuites[];

void securityModuleTest();

#ifdef __cplusplus
}
#endif

#endif
