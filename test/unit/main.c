#include <stdlib.h>
#include <unistd.h>  
#include <getopt.h>  
#include "Basic.h"
//#include "testsAdd.h"

extern char *optarg;  
//extern int optind, opterr, optopt;

void help()
{
    printf("Usage: test [options]\n");
    printf("      Run each test and output the result to stdout.\n");
    printf("\n");
    printf("Options:\n");
    printf("  -h, --help            Print this help.\n");
    printf("  -t, --trace           Print the log.\n");
    printf("  -x, --xml=prefix      Output the test results in XML files prefix-Listing.xml and prefix-Results.xml \n");
    printf("                        in the current directory.\n");
    printf("                        These two xml files can be opened by Browser with the following four files \n");
    printf("                        in the same directory,  which are provided in the share/CUnit subdirectoy:\n");
    printf("                            CUnit-List.dtd\n");
    printf("                            CUnit-List.xsl\n");
    printf("                            CUnit-Run.dtd\n");
    printf("                            CUnit-Run.xsl\n");
    printf("                        If you don't specify the prifix, these two file will be created as \n");
    printf("                        share/CUnit/Test-Listing.xml and share/CUnit/Test-Results.xml as default.\n");
    printf("\n");

}

int main( int argc, char *argv[] )
{
    int output2xml = 0;
    char specifyXml[32] = {0} ;
    int opt;  
    int option_index = 0;  
    char *optstring = "hxt";  
    static struct option long_options[] = {  
        {"help",   no_argument,       NULL, 'h'},  
        {"xml",    optional_argument, NULL, 'x'},  
        {"trace",  optional_argument, NULL, 't'},  
        {0, 0, 0, 0}  
    };  

    while ( (opt = getopt_long(argc, argv, optstring, long_options, &option_index)) != -1)  
    {  
        switch (opt){
            case 'h':
                help();
                goto out;
            case 'x':
                output2xml = 1;
                if (optarg && (0 != strlen(optarg)))
                {
                    strncpy(specifyXml, optarg, sizeof(specifyXml));
                }
                break;
            default:
                break;
        }
        /*printf("opt = %c\n", opt);  
        printf("optarg = %s\n", optarg);  
        printf("optind = %d\n", optind);  
        printf("argv[optind - 1] = %s\n",  argv[optind - 1]);  
        printf("option_index = %d\n", option_index);  */
    } 

    if(CU_initialize_registry()){
        fprintf(stderr, " Initialization of Test Registry failed. ");
        exit(EXIT_FAILURE);
    }else{
    
        addAllTests();

        if (output2xml)
        {
            if (0 != strlen(specifyXml))
            {
                CU_set_output_filename(specifyXml);
            }
            else
            {
                CU_set_output_filename("./share/CUnit/Test");
            }
            CU_list_tests_to_file();
            CU_automated_run_tests();
        }
        else
        {
            CU_basic_set_mode(CU_BRM_VERBOSE);
            CU_basic_run_tests();
            CU_cleanup_registry();
        }
    }
out:
    
    return 0;
}
