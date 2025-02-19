#ifndef _BROADCAST_SCHEDULE_H_
#define _BROADCAST_SCHEDULE_H_

#include "bcastConfig.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#define BCAST_TIMEPLAN_UNIQUE_ID "BCAST_TIMEPLAN_UNIQUE_ID"
#define BCAST_TIMEPLAN_MAX_ID    1000


#ifdef __cplusplus
extern "C"
{
#endif

status_t bcastScheduleAdd(int32_t index);
status_t bcastScheduleRemove(int32_t index);
status_t bcastSchedulePauseAdd(bcastTimePlanPauseConfig_t *timePlanPauseConfig);
status_t bcastSchedulePauseDel(bcastTimePlanPauseConfig_t *timePlanPauseConfig);
status_t bcastScheduleInit();

#ifdef __cplusplus
}
#endif

#endif

