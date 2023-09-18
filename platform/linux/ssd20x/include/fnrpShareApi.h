#ifndef _FNRP_SHARE_API_H_
#define _FNRP_SHARE_API_H_

#include "coreBaseTypes.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    char *number;
}saFnrpGetHostByNumReq_t;

typedef struct
{
    char *ip;
    uint16_t port;
}saFnrpGetHostByNumRespParam_t;

typedef void (*saFnrpGetHostByNumRespFuncPtr)(void *cbParam, ulist_t *getHostByNumRespParamList);
typedef status_t (*saFnrpGetHostByNumFuncPtr)(saFnrpGetHostByNumReq_t *req, saFnrpGetHostByNumRespFuncPtr callback, void *cbParam);

void saFnrpGetHostByNumFuncRegister(saFnrpGetHostByNumFuncPtr func);
status_t saFnrpGetHostByNum(saFnrpGetHostByNumReq_t *req, saFnrpGetHostByNumRespFuncPtr callback, void *cbParam);

#ifdef __cplusplus
}
#endif

#endif

