/**
 * @file  imNcInstanceApi.h
 * @brief imNcInstance提供的API
 * @author Shawn 2019-04-28
 */

#ifndef _IM_NCINSTANCE_API_H_
#define _IM_NCINSTANCE_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

status_t imNcInstanceInit();
status_t imNcInstanceUninit();

#ifdef __cplusplus
}
#endif

#endif

