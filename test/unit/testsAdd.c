#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "CUnit.h"
#include "Automated.h"

#include "testExample.h"
#include "securityTest.h"


void addAllTests(void)
{
    assert(NULL != CU_get_registry());
    assert(!CU_is_test_running());

    /*addExampleTests();*/
    
    securityModuleTest();
}
