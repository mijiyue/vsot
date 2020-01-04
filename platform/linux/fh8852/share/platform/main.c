#include "ipCamera.h"
#include "curlService.h"
#include "uTimer.h"
#include "logApi.h"
#include "osaTask.h"
#include "coreBaseTypes.h"

#include <getopt.h>  
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>


extern char *optarg;  

void help(char *name)
{
    printf("Usage: %s [options]\n", name);
    printf("      Run %s.\n", name);
    printf("\n");
    printf("Options:\n");
    printf("  -h, --help            Print this help.\n");
    printf("\n");
}

void user_sysinit(void)
{       
    ipCamera_t *ipc = NULL;
    
    curlSerivceInit();

    ipc = ipCameraNew("ipCamera1");

    ipCameraDestroy(ipc);
    ipc = NULL;

}

void user_syskill()
{  
    uint32_t time_ret = 0;
    struct timeval t1, t2;
    
    while(1)
    {
        gettimeofday(&t1, NULL);
        usleep(50*1000);
        gettimeofday(&t2, NULL);
        
        time_ret = uTimerAdjust(t1, t2);
        uTimerRun(time_ret);

    }
}

int main( int argc, char *argv[] )
{
    int opt;  
    int option_index = 0;  
    char *optstring = "h";  
    static struct option long_options[] = {  
        {"help",   no_argument,       NULL, 'h'},  
        {0, 0, 0, 0}  
    };  

    while ( (opt = getopt_long(argc, argv, optstring, long_options, &option_index)) != -1)  
    {  
        switch (opt){
            case 'h':
                help(argv[0]);
                goto out;
            default:
                break;
        }

    } 
    logInfo("Main Thread", "----Platform Console----\n");


    main_v2lin();

out:    
    return 0;
}

