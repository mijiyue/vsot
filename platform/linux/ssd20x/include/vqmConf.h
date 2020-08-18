#ifndef __VQM_CONF_H__
#define __VQM_CONF_H__

//#include "vxWorks.h"
#include "coreBaseTypes.h"

typedef struct vqmProfile_t
{
    char demo;
}vqmProfile_t;


typedef struct vqmCfg_t
{
    int32_t sessionReport;
    int32_t intervalReport;
    int32_t intervalPeriod;
    int32_t moslqWarning;
    int32_t moslqCritical;
    int32_t phoneReport;
    int32_t webReport;
    int32_t delayWarning;
    int32_t delayCritical;
    vqmProfile_t profile; 
}vqmCfg_t;

int32_t vqmSessionReportGet();

int32_t vqmIntervalReportGet();

int32_t vqmIntervalPeriodGet();

int32_t vqmMoslqWarningGet();

int32_t vqmMoslqCriticalGet();

int32_t vqmDelayWarningGet();

int32_t vqmDelayCriticalGet();

int32_t vqmPhoneReportGet();

void vqmPhoneReportSet(int32_t phoneReport);

int32_t vqmWebReportGet();

#endif
