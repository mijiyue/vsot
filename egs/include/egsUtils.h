/**
 * @file egsUtils.h
 * @brief EGS 主处理模块头文件定义
 * @author Candy 2020-03-30
 */

#ifndef _EGS_UTILS_H
#define _EGS_UTILS_H

#include "coreBaseTypes.h"
#include "storageApi.h"
#include "egsApi.h"
#include "egsMain.h"

#ifdef __cplusplus
extern "C" {
#endif

const char *egsOpenTypeStrGet(relayOpenType_e type);

const char *egsOpenResultStrGet(relayOpenResult_e result);

const char *egsProfileTypeStrGet(egsProfileRepeatType_e type);

const char *egsPwdTypeStrGet(egsPwdType_e type);

const char *egsCardTypeStrGet(egsCardType_e type);

const char *egsTableStatusStrGet(egsTableStatus_e status);

const char *egsEventToString(egsEventType_e event);

const char *egsReportToString(egsReportType_e type);

const char *egsStatusToString(egsStatus_e status);

const char *egsTimerTypeToString(egsTimerType_e type);

status_t egsIdentityInfoSave(idCardInfo_t *info);
status_t egsIdentityPictureSave(idCardInfo_t *info);


#ifdef __cplusplus
}
#endif

#endif

