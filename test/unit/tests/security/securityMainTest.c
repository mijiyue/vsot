#include <stdlib.h>
#include <string.h>
#include "CUnit.h"
#include "securityTest.h"
#include "coreBaseTypes.h"

void securityModuleTest()
{
    if(CUE_SUCCESS != CU_register_suites(inputTestSuites)){
        fprintf(stderr, "Register inputTestSuites failed - %s ", CU_get_error_msg());
        exit(EXIT_FAILURE);
    }

    if(CUE_SUCCESS != CU_register_suites(outputTestSuites)){
        fprintf(stderr, "Register outputTestSuites failed - %s ", CU_get_error_msg());
        exit(EXIT_FAILURE);
    }

    if(CUE_SUCCESS != CU_register_suites(tamperTestSuites)){
        fprintf(stderr, "Register tamperTestSuites failed - %s ", CU_get_error_msg());
        exit(EXIT_FAILURE);
    }

}

