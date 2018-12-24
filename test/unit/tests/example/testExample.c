#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "CUnit.h"
#include "Automated.h"

#include "example.h"
#include "testExample.h"


/**//*---- test cases ------------------*/
static void testIQJ()
{
        CU_ASSERT_EQUAL(maxi(1,1),1);
        CU_ASSERT_EQUAL(maxi(0,-0),0);
}

static void testIGJ()
{
        CU_ASSERT_EQUAL(maxi(2,1),2);
        CU_ASSERT_EQUAL(maxi(0,-1),0);
        CU_ASSERT_EQUAL(maxi(-1,-2),-1);
}

static void testILJ()
{
        CU_ASSERT_EQUAL(maxi(1,2),2);
        CU_ASSERT_EQUAL(maxi(-1,0),0);
        CU_ASSERT_EQUAL(maxi(-2,-1),-1);
}

static CU_TestInfo testcases[] = {
        {"Testing i equals j:", testIQJ},
        {"Testing i greater than j:", testIGJ},
        {"Testing i less than j:", testILJ},
        CU_TEST_INFO_NULL
};
/**//*---- test suites ------------------*/
static int suite_success_init(void) 
{ 
    return 0; 
}
static int suite_success_clean(void)
{ 
    return 0; 
}
static void suite_success_setup(void)
{ 
    return ; 
}
static void suite_success_teardown(void)
{ 
    return ; 
}


static CU_SuiteInfo suites[] = {
    {"Testing the function maxi:", suite_success_init, suite_success_clean, suite_success_setup, suite_success_teardown, testcases},
    CU_SUITE_INFO_NULL
};


void addExampleTests(void)
{
    if(CUE_SUCCESS != CU_register_suites(suites)){
            fprintf(stderr, "Register suites failed - %s ", CU_get_error_msg());
            exit(EXIT_FAILURE);
    }
}
