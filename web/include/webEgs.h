/**
 * @file webEgs.h
 * @brief webEGS配置的API
 * @author Tom 2020-03-31
 */
 
#ifndef _WEB_EGS_H_
#define _WEB_EGS_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "egsDbApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    EGS_BUTTON_NORMAL,
    EGS_BUTTON_ADD,
    EGS_BUTTON_DOOR_DEL_All,
    EGS_BUTTON_DOOR_DEL,
    EGS_BUTTON_MODIFY,
    EGS_BUTTON_CARD_ADD,
    EGS_BUTTON_CARD_DEL_All,    
    EGS_BUTTON_CARD_DEL,
    EGS_BUTTON_LOG_DEL_All,
    EGS_BUTTON_GET_INDEX,
    
}egsButtonType_e;

void AccessFreeRead();
void egsCardListAllAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsCardListAccessCountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsCardListAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void AccessUsrIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrprofileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrsourceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrdoubleAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrissuingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsruserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrdepartmentRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrnumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrsecNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrsubNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrpasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrotherRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrstatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrcardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessUsrinfoIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void AccessPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessPageIndexShowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessPageSelectGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );

void AccessPageIndexPlusRead();


RLSTATUS allPagesDefaultPostHandler(environment *pEnv,void *pObject,	void *pInputBuf, sbyte *pArgs);

void accessWriteInfo(accessUsrInfo_t *info);

/****************************Profile table*************************************/
void AccessProfileTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void getAccessProfileTableLength(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void GetAccessProfileSelect(environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs);
RLSTATUS LoadProfileIndex(environment *pEnv, sbyte *pPostData,ubyte4 totalBytesRead);
void AccessProfileNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void AccessProfileSunStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileMonStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileTueStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileWedStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileThuStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileFriStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileSunFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileMonFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileTueFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileWedFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileThuFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileFriFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileSatFromRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileSunToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileMonToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileTueToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileWedToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileThuToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileFriToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessProfileSatToRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void AccessProfileTabIndexPlusRead();
int getcurrentProfileTabIndex();


/******************************IC Card Reader**********************************/
void egsAdminCardTabInit();
void egsAdminCardPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AdminCardPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AdminCardPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void GetAdminCardPageSelect(environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs);
void egsAdminCardAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AdminCardIndexRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void EgsAdminCardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void EgsAdminCardDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void EgsAdminCardTypeRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void EgsAdminIdRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );



void egsLogPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void LogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void LogPageIndexShowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void GetLogPageSelect( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs);
void LogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void DoorInfoTabLenRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void LogPageIndexPlusRead();
void egsAdminCardPageIndexPlus();


void AccessLogDoorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessLogIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void AccessDoorFreeRead();

int getEgsTableParameter(environment *pEnv, accessUsrInfo_t *info);
int JudgeNumber(char *sr);


#ifdef __cplusplus
}
#endif

#endif
