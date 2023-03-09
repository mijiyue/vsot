/**
 * @file osa.h
 * @brief os adapter
 */
#ifndef _OSA_H_
#define _OSA_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__
#include <vxWorks.h>
#include <sys/times.h>

int fcntl(int fd, int cmd, int arg);

int snprintf (char *str, size_t count, const char *fmt, ...);
int gettimeofday(struct timeval *tp, struct timezone *zp);
    
int strcasecmp(const char *str1, const char *str2);
int strncasecmp(const char *str1, const char *str2,int len);

/**
 * @brief 获取系统开启启动时间
 * @param void
 * @return 返回开机启动的秒数
 */
int32_t osaGetSysRunningTime();

#else

#include <sys/time.h>

#ifdef __cplusplus
extern "C" {
#endif


// This function must be called ASAP in main()
extern int v2lin_init(void);

extern unsigned long tickGet (void);
extern int routeAdd
    (
    char *destination,  /* inet addr or name of route destination      */
    char *gateway       /* inet addr or name of gateway to destination */
    );
extern int routeDelete
    (
    char *destination,  /* inet addr or name of route destination      */
    char *gateway       /* inet addr or name of gateway to destination */
    );

int sysClkRateGet (void);
void sysClkRateSet(int ticks);

status_t osaGetProcessor();
int32_t osaGetMemorySize();
int32_t osaGetFlashSize();

status_t osaGetLinuxKernelVersion(char *version);
status_t osaGetAndroidVersion(char *version);

/**
 * @brief 获取系统开启启动时间
 * @param void
 * @return 返回开机启动的秒数
 */
int32_t osaGetSysRunningTime();
bool_t systemServiceIsStopped(char *deamon);

bool_t systemServiceIsRunning(char *deamonName);

bool_t systemServiceStart(char *deamon);

bool_t systemServiceStop(char *deamon);

void osaUpdateSysTimeBase(struct timeval oldTime, uint32_t elapsedMs);

unsigned long osaLongTimeSpanCompute(unsigned long val1, unsigned long val2);
unsigned int osaIntTimeSpanCompute(unsigned int val1, unsigned int val2);

unsigned long osaGetSysUpMs();
unsigned long osaGetSysUpSeconds();
struct timeval osaGetSysUpTime();

status_t osaSetTimer(int tm_year,int tm_mon,int tm_mday,int tm_hour,int tm_min, int tm_sec, int secOffset);
status_t osaSetTime(int tm_year,int tm_mon,int tm_mday,int tm_hour,int tm_min, int tm_sec, int secOffset);

status_t osaGetTimeFromSntpServer(const char *pServerAddr, int32_t timeout, struct timespec *sntpTime);
status_t osaUpdateTimeZone(char *tzString);

/**
 * @ 获取当前时区与UTC的偏移量，
 * @ 例如，返回-430 表示比UTC（格林威治时间）晚4小时30分钟 
 * @ 发生错误时返回-1
 */
int32_t osaTimeZoneOffsetGet();
#if 0
/*
**  Round-Robin Scheduling Control
**
**  The following three functions are unique to v2pthreads.
**  They are used to manipulate a global system setting which affects all
**  tasks spawned or initialized after the round-robin control call is made.
**  They have no effect on tasks spawned or initialized prior to the call.
**  Round-Robin scheduling causes tasks at the same priority level to be
**  scheduled on a 'time-sliced' basis within that priority level, so that
**  all tasks at a given priority level get an equal opportunity to execute.
**  Round-robin scheduling is TURNED OFF by default.
*/

extern void disableRoundRobin(void);
extern void enableRoundRobin(void);
extern BOOL roundRobinIsEnabled(void);
extern STATUS kernelTimeSlice(int ticks_per_quantum);

/*
**  taskLib Function Prototypes
*/

STATUS taskActivate(int taskId);
STATUS taskDeleteForce(int taskId);
STATUS taskSuspend(int taskId);
STATUS taskResume(int taskId);
STATUS taskRestart(int taskId);

STATUS taskLock(void);
STATUS taskUnlock(void);
STATUS taskSafe(void);
STATUS taskUnsafe(void);

STATUS taskIdVerify(int taskId);
int taskIdSelf(void);
int taskIdDefault(int taskId);
BOOL taskIsReady(int taskId);
BOOL taskIsSuspended(int taskId);
int taskIdListGet(int list[], int maxIds);
int taskListCheck();
void taskNeedCheck();


// additinal utility functions

//int semList(FILE * out, int mem);
//int taskList(FILE * out, int mem);
//int msgQList(FILE * out,int mem);
//int wdogShow(FILE * out);
char * VxWorksError(STATUS status);
void process_wdog(void);

#endif


#ifndef howmany
#define     howmany(x, y) ((unsigned int)(((x)+((y)-1)))/(unsigned int)(y))
#endif       /* howmany */


#ifdef __cplusplus
}
#endif

#endif /*__VXWORKS_OS__*/

#ifdef __cplusplus
extern "C" {
#endif

unsigned int osaGenerateRandomSeed();

#ifdef __cplusplus
}
#endif

#endif /*_OSA_H_*/
