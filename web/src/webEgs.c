/**
 * @file webEgs.c
 * @brief vSot egs webegs 相关配置的接口
 * @author Tom 2020-03-31
 */

#include "webEgs.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "nmApi.h"
#include "cfmApi.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "rc_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MaxStringSize              20
#define ADMIN_CARD_NUM_PPAGE       10
#define IM_TIME_PROFILE_NUM_MAX    4

STATIC char *imWebEgsName = "vsot.web.egs";

STATIC egsSearchResult_t *searchResult = NULL;
STATIC egsSearchResult_t *cardSearchResult = NULL;
STATIC egsSearchResult_t *doorLogSearchResult = NULL;

STATIC unsigned short curAdminCardPageIdOnShow = 0;
STATIC unsigned short currAdminCardIndex = 0;
STATIC unsigned short curAdminCardPageId = 0;

STATIC unsigned short currentAccessIndex = 0;
STATIC unsigned short curAcPageIndex = 1;      /*远程列表当前选择的page*/
STATIC unsigned short acPageIndex = 1;         /*远程列表page索引*/

STATIC int curLogPageIndex = 1;           /*开门日志当前选择的page*/
STATIC int logPageIndex = 1;              /*开门日志page索引*/

STATIC sbyte4 mmiProfileIndex = 0;
STATIC int currentProfileIndex = 0;

int JudgeNumber(char *sr)
{
	if(sr == NULL)
		return ERROR;
	else
	{
		while(*sr != '\0')
		{
			if((*sr-'0' >=0)&&(*sr-'0' <= 9) ||('.' ==*sr) )
				sr++;
			else
				return ERROR;
		}
	}
	return OK;	
}

void egsCardListAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", egsCardListTotalGet());
}

extern void egsAdminCardPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    curAdminCardPageIdOnShow = 1; 
    if(cardSearchResult != NULL)
    {
        freeSearchResult(cardSearchResult, NULL);
    }
    cardSearchResult = NULL;
}

void AdminCardPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int cardNumber = 0;

    cardNumber = (egsCardListTotalGet());
    if (cardNumber%ADMIN_CARD_NUM_PPAGE== 0)
    {
        sprintf(pOutputBuf,"%d",cardNumber/ADMIN_CARD_NUM_PPAGE);
    }
    else
    {
        sprintf(pOutputBuf,"%d",(cardNumber/ADMIN_CARD_NUM_PPAGE+1));
    }
}

void AdminCardPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",curAdminCardPageIdOnShow);
}

void GetAdminCardPageSelect(environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs)
{
    if (curAdminCardPageIdOnShow == curAdminCardPageId)
    {
        strcpy((sbyte *) pOutputBuf, "SELECTED");
    }
    else
        strcpy((sbyte *) pOutputBuf, " ");
}

void egsAdminCardPageIndexPlus()
{
    curAdminCardPageIdOnShow++;
}

void egsAdminCardTabInit()
{
    if(cardSearchResult != NULL)
    {
        freeSearchResult(cardSearchResult, NULL);
    }
    cardSearchResult = NULL;

}

void egsAdminCardAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{    
    sprintf(pOutputBuf, "%d", egsCardListTotalGet());
}

void AdminCardIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs); 
    
    if(cardSearchResult == NULL)
    {
        cardSearchResult = GetegsCardInfoBySearchType(GET_EGS_INFO);
    }
    sprintf((char*)pOutputBuf, "%d", index);
}

void EgsAdminCardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);
 
    if(cardSearchResult)
    {
        index = (cardSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", cardSearchResult->table[index + 5]);
    }
}

void EgsAdminCardDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(cardSearchResult)
    {
        index = (cardSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", cardSearchResult->table[index + 3]);
    }
}

void EgsAdminCardTypeRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(cardSearchResult)
    {
        index = (cardSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(cardSearchResult->table[index + 1]));
    }
}

void EgsAdminIdRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    int index = GetIndexEx(pEnv,0,pArgs);
    if(cardSearchResult)
    {
        index = (cardSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(cardSearchResult->table[index]));
    }

}

void egsLogPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    logPageIndex = 1;
}

void LogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    unsigned int logNumber = 0;

    logNumber = doorLogsListTotalGet();
    if (logNumber%100 == 0)
    {
        sprintf(pOutputBuf,"%d",logNumber/100);
    }
    else
    {
        sprintf(pOutputBuf,"%d",(logNumber/100+1));
    }
}

void LogPageIndexShowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",logPageIndex);
}

void GetLogPageSelect( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs)
{
    if (logPageIndex == curLogPageIndex)
    {
        STRCPY((sbyte *) pOutputBuf, "SELECTED");
    }
    else
        STRCPY((sbyte *) pOutputBuf, " ");
}

void LogPageIndexPlusRead()
{
    logPageIndex++;
}

void LogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%u",doorLogsListTotalGet());
}

void DoorInfoTabLenRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber = doorLogsListTotalGet();

    if (logNumber > 100)
    {
        if ((logNumber-(curLogPageIndex-1)*100) < 100)
        {
            logNumber = (logNumber-(curLogPageIndex-1)*100);
        }
        else
        {
            logNumber = 100;
        }
        
    }
    sprintf(pOutputBuf,"%d",logNumber);
}

void AccessLogDoorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult == NULL)
    {
        doorLogSearchResult = getDoorLogsInfoGetBySearchType(GET_EGS_INFO);
    }
    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        
        logDebug(imWebEgsName, "test2 is %s.", doorLogSearchResult->table[1]);
        sprintf((char*)pOutputBuf, "%d", atoi(doorLogSearchResult->table[index + 1]));
    }
}

void AccessLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        logDebug(imWebEgsName, "test4 is %s.", doorLogSearchResult->table[3]);
        sprintf((char*)pOutputBuf, "%d", atoi(doorLogSearchResult->table[index + 3]));
    }
}

void AccessLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        logDebug(imWebEgsName, "test5 is %s.", doorLogSearchResult->table[4]);
        sprintf((char*)pOutputBuf, "%d", atoi(doorLogSearchResult->table[index + 4]));
    }

}

void AccessLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", doorLogSearchResult->table[index + 6]);
    }

}

void AccessLogIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        logDebug(imWebEgsName, "test1 is %s.", doorLogSearchResult->table[7]);
        sprintf((char*)pOutputBuf, "%d", atoi(doorLogSearchResult->table[index + 7]));
    }

}

void AccessLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(doorLogSearchResult)
    {
        index = (doorLogSearchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(doorLogSearchResult->table[index + 3]));
    }

}

void AccessDoorFreeRead()
{
   if(doorLogSearchResult != NULL)
   {
       freeSearchResult(doorLogSearchResult, NULL);
   }
   doorLogSearchResult = NULL;
}

#if 0
void ReadEgsProfileSunStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    char   pTempString[40];
 
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
 
        if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 0))
            STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
    }
    return;
}
 
void ReadEgsProfileMonStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    char   pTempString[40];
 
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
 
        if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 1))
            STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
    }
    return;
}
 
void ReadEgsProfileTueStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
   sbyte4  receivedOption;
   char   pTempString[40];
 
   if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
   {
       receivedOption = ATOI( pTempString );
       *((sbyte *)pOutputBuf) = '\0';
 
       if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 2))
           STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
   }
   return;
}

void ReadEgsProfileWedStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    char   pTempString[40];
 
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
 
        if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 3))
            STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
    }
    return;
}
 
void ReadEgsProfileThuStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    char   pTempString[40];
 
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
 
        if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 4))
            STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
    }
    return;
}
 
void ReadEgsProfileFriStatus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    char   pTempString[40];
 
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
 
        if ( receivedOption == imTimeProfileStatusGet(mmiProfileIndex, 5))
            STRCPY((sbyte *) pOutputBuf, kVD_SelectedString);
    }
    return;
 }
#endif

void ReadEgsProfileName(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
//     imTimeProfileNameGet(mmiProfileIndex, (char *)pOutputBuf);
     return;
}

 void AccessProfileTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
 {
     char test[8];
     int len;
 
//     len = strlen(pArgs);
//     MEMSET(test,0,8);
//     STRNCPY(test,pArgs+1,len-2);
 
//     currentProfileIndex = (atoi(test));
//     logDebug(imWebEgsName, "currentProfileIndex is %d, pArgs is %s, pArgs +1 is %s,len  %d.", currentProfileIndex, pArgs, pArgs+1, len);
 }

void getAccessProfileTableLength(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
     sprintf(pOutputBuf,"%d", IM_TIME_PROFILE_NUM_MAX);
}

void AccessProfileIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",currentProfileIndex +1);
}

void GetAccessProfileSelect( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs)
{
    if (currentProfileIndex == mmiProfileIndex)
    {
        strcpy((sbyte *) pOutputBuf, "SELECTED");
    }
    else
        strcpy((sbyte *) pOutputBuf, " ");
}

void AccessProfileTabIndexPlusRead()
{
    currentProfileIndex++;
}

RLSTATUS LoadProfileIndex( environment *pEnv, sbyte *pPostData,ubyte4 totalBytesRead)
{
    RLSTATUS    status = -100;
    sbyte       profileName [32];
    
    if ( OK != CgiLookup(pEnv, "Profile_Entry", profileName, 32) )
        return status ;
    else
    {
        mmiProfileIndex=atoi(profileName)-1;
        status = OK;
    }

    return status;
}

int getcurrentProfileTabIndex()
{
    return mmiProfileIndex;
}

void AccessPageInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int accessNumber = 0;
    
    accessNumber = accessUsrListTotalGet();

    if (curAcPageIndex < 1 || curAcPageIndex > ((accessNumber%15)?(accessNumber/15+1):(accessNumber/15)))
    {
        curAcPageIndex = 1;
    }
    acPageIndex = 1;
}

void AccessPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int accessNumber = 0;

    accessNumber = accessUsrListTotalGet();
    if (accessNumber%15 == 0)
    {
        sprintf(pOutputBuf,"%d",accessNumber/15);
    }
    else
    {
        sprintf(pOutputBuf,"%d",(accessNumber/15+1));
    }

}

void AccessPageIndexShowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",acPageIndex);
}

void AccessPageSelectGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    if (acPageIndex == curAcPageIndex)
    {
        strcpy((sbyte *) pOutputBuf, "SELECTED");
    }
    else
        strcpy((sbyte *) pOutputBuf, " ");
}

void AccessPageIndexPlusRead()
{
    acPageIndex++;
}

void AccessFreeRead()
{
   if(searchResult != NULL)
   {
       freeSearchResult(searchResult, NULL);
   }
   searchResult = NULL;
}

void egsCardListAllAmountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int accessNumber = accessUsrListTotalGet();

    sprintf(pOutputBuf,"%d",accessNumber);
}

void egsCardListAccessCountRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int accessNumber = accessUsrListTotalGet();
    
    sprintf(pOutputBuf,"%d",accessNumber);
}

void AccessUsrIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);
    
    if(searchResult == NULL)
    {
        searchResult = getInfoBySearchType(GET_EGS_INFO);
    }
    sprintf((char*)pOutputBuf, "%d", index); 
}

void AccessUsrprofileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(searchResult->table[index + 1]));
    }
}

void AccessUsrsourceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(searchResult->table[index + 2]));
    }
}

void AccessUsrdoubleAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(searchResult->table[index + 3]));
    }
}

void AccessUsrissuingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
 /*   int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 5]);
    }*/

    int index = GetIndexEx(pEnv,0,pArgs);
    accessUsrInfo_t info;

    memset(&info, 0, sizeof(accessUsrInfo_t));
    accessUsrInfoGetByIndex(index-1,&info);
    sprintf((char*)pOutputBuf, "%s", info.issuingTime);
}

void AccessUsruserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 6]);
    }
}

void AccessUsrdepartmentRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 7]);
    }
}

void AccessUsrnumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 8]);
    }
}

void AccessUsrsecNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 9]);
    }
}

void AccessUsrsubNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 10]);
    }
}

void AccessUsrpasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 11]);
    }
}

void AccessUsrotherRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 13]);
    }
}

void AccessUsrstatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(searchResult->table[index + 4]));
    }
}

void AccessUsrcardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%s", searchResult->table[index + 12]);
    }
}

void AccessUsrinfoIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int index = GetIndexEx(pEnv,0,pArgs);

    if(searchResult)
    {
        index = (searchResult->column)*index;
        sprintf((char*)pOutputBuf, "%d", atoi(searchResult->table[index]));
    }
}

int getEgsTableParameter(environment *pEnv, accessUsrInfo_t *info)
{
    char tempmessage[MaxStringSize];
    char tempName[MaxStringSize];
    char tempPassword[MaxStringSize];
    char tempCardId[MaxStringSize];
    char tempStatus[MaxStringSize];
    char tempNum[MaxStringSize];
    char tempSecNum[MaxStringSize];
    char tempDepartment[MaxStringSize];
    char tempSubNum[MaxStringSize];
    char tempDoubleAuth[MaxStringSize];
    char tempOtherInfo[MaxStringSize];
    char tempProfile[MaxStringSize];
    char tempSource[MaxStringSize];

    memset(tempmessage, 0, sizeof(tempmessage));

    if ((OK == CgiLookup(pEnv, "EGS_AccessUserName_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_Password_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_AccCardID_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_Number_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_Status_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_SecNumber_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_AccessDept_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_SubNumber_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_Source_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_DualAuth_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_AccessOther_W", tempmessage, MaxStringSize))
        || (OK == CgiLookup(pEnv, "EGS_AccessProfile_W", tempmessage, MaxStringSize)))
    {
        memset(tempName, 0, sizeof(tempName));
        if(OK == CgiLookup(pEnv, "EGS_AccessUserName_W", tempName, sizeof(tempName)))
        { 
          /*if(0 == strlen(tempName)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }   */  
            memset(info, 0, sizeof(accessUsrInfo_t));
            memcpy(info->userName, tempName, sizeof(tempName));
         }
        
        memset(tempPassword, 0, sizeof(tempPassword));
        if(OK == CgiLookup(pEnv, "EGS_Password_W", tempPassword, sizeof(tempPassword)))
        {        
          /*if(0 == strlen(tempPassword)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }     */
            memcpy(info->accessCode, tempPassword, sizeof(tempPassword));
        }
    
        memset(tempCardId, 0, sizeof(tempCardId));
        if(OK == CgiLookup(pEnv, "EGS_AccCardID_W", tempCardId, sizeof(tempCardId)))
        {        
          /*if(0 == strlen(tempCardId)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }  */  
            memcpy(info->cardId, tempCardId, sizeof(tempCardId));
    
        }
    
        memset(tempNum, 0, sizeof(tempNum));
        if(OK == CgiLookup(pEnv, "EGS_Number_W", tempNum, sizeof(tempNum)))
        {        
          /*if(0 == strlen(tempNum)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }     */
            memcpy(info->number, tempNum, sizeof(tempNum));
        }
                   
        memset(tempStatus, 0, sizeof(tempStatus));
        if(OK == CgiLookup(pEnv, "EGS_Status_W", tempStatus, sizeof(tempStatus)))
        {            
            info->status = atoi(tempStatus);
        }
    
        memset(tempSecNum, 0, sizeof(tempSecNum));
        if(OK == CgiLookup(pEnv, "EGS_SecNumber_W", tempSecNum, sizeof(tempSecNum)))
        {        
          /*if(0 == strlen(tempSecNum)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }  */   
            memcpy(info->secNumber, tempSecNum, sizeof(tempSecNum)); 
        }
    
        memset(tempDepartment, 0, sizeof(tempDepartment));
        if(OK == CgiLookup(pEnv, "EGS_AccessDept_W", tempDepartment, sizeof(tempDepartment)))
        {        
         /*if(0 == strlen(tempDepartment)) 
            {
             VD_ERROR_ClearError("IP");
             VD_ERROR_RegisterError("IP", -7001, NULL);
             return ERROR;
            } */ 
            memcpy(info->department, tempDepartment, sizeof(tempDepartment)); 
        }
    
        memset(tempSubNum, 0, sizeof(tempSubNum));
        if(OK == CgiLookup(pEnv, "EGS_SubNumber_W", tempSubNum, sizeof(tempSubNum)))
        {        
          /*if(0 == strlen(tempSubNum)) 
            {
                 VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }     */
            memcpy(info->subNumber, tempSubNum, sizeof(tempSubNum)); 
        }
    
        memset(tempSource, 0, sizeof(tempSource));
        if(OK == CgiLookup(pEnv, "EGS_Source_W", tempSource, sizeof(tempSource)))
        {        
          /*if(0 == strlen(tempSource)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
            }     */
            info->source = atoi(tempSource); 
        }
                   
        memset(tempDoubleAuth, 0, sizeof(tempDoubleAuth));
        if(OK == CgiLookup(pEnv, "EGS_DualAuth_W", tempDoubleAuth, sizeof(tempDoubleAuth)))
        {            
            info->doubleAuth = atoi(tempDoubleAuth);
        }
        
        memset(tempOtherInfo, 0, sizeof(tempOtherInfo));
        if(OK == CgiLookup(pEnv, "EGS_AccessOther_W", tempOtherInfo, sizeof(tempOtherInfo)))
        {        
            /*if(0 == strlen(tempSubNum)) 
            {
                VD_ERROR_ClearError("IP");
                VD_ERROR_RegisterError("IP", -7001, NULL);
                return ERROR;
                }     */
            memcpy(info->otherInfo, tempOtherInfo, sizeof(tempOtherInfo)); 
        }
                   
        memset(tempProfile, 0, sizeof(tempProfile));
        if(OK == CgiLookup(pEnv, "EGS_AccessProfile_W", tempProfile, sizeof(tempProfile)))
        {            
            info->profileId = atoi(tempProfile);  
        }
        return OK;
    }

}

RLSTATUS allPagesDefaultPostHandler(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    RLSTATUS status = OK;
    int buttontype = 0;
    int type=0;
    char *tempindex = NULL;
    
    char id[40];
    char tmp[4];
    char buttonholder[MaxStringSize];
    char tempDeleteId[MaxStringSize];
    char tempModify[MaxStringSize];
    char pageIndex[MaxStringSize];
    
    accessUsrInfo_t info;
    egsCardInfo_t cardInfo;
    doorLogsInfo_t loginfo;

    memset(buttonholder, 0, sizeof(buttonholder));

    if(OK == CgiLookup(pEnv, "Add", buttonholder, MaxStringSize))/*添加按钮*/
    {
        buttontype = EGS_BUTTON_ADD;
    }
            
    else if(OK == CgiLookup(pEnv, "DefaultDoorDeleteAll", buttonholder, MaxStringSize))/*全部删除按钮*/
    {
        buttontype = EGS_BUTTON_DOOR_DEL_All;
    }

    else if(OK == CgiLookup(pEnv, "DefaultDelete", buttonholder, MaxStringSize))/*删除按钮*/
    {
        buttontype = EGS_BUTTON_DOOR_DEL;
    }

    else if(OK == CgiLookup(pEnv, "DefaultModify", buttonholder, MaxStringSize))/*修改按钮*/
    {
        buttontype = EGS_BUTTON_MODIFY;
    }
    
    else if(OK == CgiLookup(pEnv, "AddCard", buttonholder, MaxStringSize))/*card添加按钮*/
    {
        buttontype = EGS_BUTTON_CARD_ADD;
    }
    else if(OK == CgiLookup(pEnv, "CardDeleteAll", buttonholder, MaxStringSize))/*card全部删除按钮*/
    {
        buttontype = EGS_BUTTON_CARD_DEL_All;
    }
    else if(OK == CgiLookup(pEnv, "CardDelete", buttonholder, MaxStringSize))/*card删除按钮*/
    {
        buttontype = EGS_BUTTON_CARD_DEL;
    }
    else if(OK == CgiLookup(pEnv, "DefaultDeleteAll", buttonholder, MaxStringSize))/*egslog删除按钮*/
    {
        buttontype = EGS_BUTTON_LOG_DEL_All;
    }
    else if(OK == CgiLookup(pEnv, "EGS_AccIDTabEntry", buttonholder, MaxStringSize))/*获取下表*/
    {
        buttontype = EGS_BUTTON_GET_INDEX;
    }  

    switch(buttontype)
    {
        case EGS_BUTTON_ADD:
        {         
            getEgsTableParameter(pEnv, &info);
            if (0 > accessUsrInfoAdd(&info))
            {
                logError(imWebEgsName, "userName set failure %d.", accessUsrInfoAdd(&info));
                return ERROR;       
            }
            break;
        }

        case EGS_BUTTON_DOOR_DEL_All:
        {
            if (0 > accessUsrInfoDelAll())
            {
                logError(imWebEgsName, "accessinfo delete failed %d.", accessUsrInfoDelAll());
                return ERROR;
            }
            break;
        }

        case EGS_BUTTON_DOOR_DEL:
        {
            memset(tempDeleteId, 0, sizeof(tempDeleteId));
            if(OK == CgiLookup(pEnv, "EGS_SelectCheckBox_Sets", tempDeleteId, sizeof(tempDeleteId)))
            { 
                if (strlen(tempDeleteId) == 0)
                {
                 //   VD_ERROR_ClearError("IP");
                 //   VD_ERROR_RegisterError("IP", -1408, NULL);
                    return ERROR;
                }
                tempindex = strtok(tempDeleteId,";");

                accessUsrInfoDelById(atoi(tempindex));

                while(tempindex != NULL)
                {     
                    tempindex = strtok(NULL,";");
                    if (tempindex != NULL)
                    {   
                        accessUsrInfoDelById(atoi(tempindex));
                    }     
                }            
            }
            break;
        }
        
       case EGS_BUTTON_MODIFY:
        {
            memset(tempModify, 0, sizeof(tempModify));          
            if(OK == CgiLookup(pEnv, "AccessModify_R", tempModify, sizeof(tempModify)))
            {
                if (strlen(tempModify) == 0)
                {
                 //   VD_ERROR_ClearError("IP");
                 //   VD_ERROR_RegisterError("IP", -1408, NULL);
                    return ERROR;
                }
                
                memset(&info, 0, sizeof(accessUsrInfo_t));
                tempindex = strtok(tempModify,";");

                getEgsTableParameter(pEnv, &info);
                accessUsrInfoSetById(&info, atoi(tempindex));                  
            }
            break;
       }

        case EGS_BUTTON_CARD_ADD:
        {
           memset(&cardInfo, 0, sizeof(egsCardInfo_t)); 
           memset(id, 0, sizeof(id));
           if(OK == CgiLookup(pEnv, "EGS_ICCard_ID", id, sizeof(id)))
           {
               if(strlen(id)==0)
               {
                //   VD_ERROR_ClearError("IP");
                //   VD_ERROR_RegisterError("IP", -10020, NULL);
                   return ERROR;
               }
               memcpy(cardInfo.cardId, id, sizeof(id));
           }  
           memset(tmp, 0, sizeof(tmp));
           if(OK==CgiLookup(pEnv,"EGS_ICCard_Type",tmp,sizeof(tmp)))
           {
                type = atoi(tmp);
                cardInfo.type = type;
           }
           
           if(ERROR==JudgeNumber(id))
            {
              //  VD_ERROR_ClearError("IP");
              //  VD_ERROR_RegisterError("IP", -10020, NULL);
                return ERROR;
            }    
           egsCardInfoAdd(&cardInfo);
           break;
        }

        case EGS_BUTTON_CARD_DEL_All:
        {
            logDebug(imWebEgsName, "egsCardInfoDelAll.");
            if (0 > egsCardInfoDelAll())
            {
                logError(imWebEgsName, "accessinfo delete failed %d.", accessUsrInfoDelAll());
                return ERROR;
            }
            break;
        }
        
        case EGS_BUTTON_CARD_DEL:
        {
            memset(tempDeleteId, 0, sizeof(tempDeleteId));
            if(OK == CgiLookup(pEnv, "EGS_AdminCardCBox_Sets", tempDeleteId, sizeof(tempDeleteId)))
            { 
                if (strlen(tempDeleteId) == 0)
                {
                 //   VD_ERROR_ClearError("IP");
                 //   VD_ERROR_RegisterError("IP", -1408, NULL);
                    return ERROR;
                }
                tempindex = strtok(tempDeleteId,";");

                egsCardInfoDelById(atoi(tempindex));

                while(tempindex != NULL)
                {     
                    tempindex = strtok(NULL,";");
                    if (tempindex != NULL)
                    {   
                        egsCardInfoDelById(atoi(tempindex));
                    }     
                }            
            }
            break;
        }

        case EGS_BUTTON_LOG_DEL_All:
        {
            if (0 > doorLogsInfoDelAll())
            {
                logError(imWebEgsName, "accessinfo delete failed %d.", accessUsrInfoDelAll());
                return ERROR;
            }
            break;
        }

        case EGS_BUTTON_GET_INDEX:
        {
            if(OK == CgiLookup(pEnv, "EGS_AccIDTabEntry", pageIndex, sizeof(pageIndex)))
            {
                curAcPageIndex = atoi(pageIndex);
            }
            break;
        }

    }
    return OK;
}

static Boolean MACRO_CompareIndexedValues(void *p_idxObj1, void *p_idxObj2)
{
    if (((IndexedElement *)p_idxObj1)->p_sdrObject == 
        ((IndexedElement *)p_idxObj2)->p_sdrObject)
        return TRUE;

    return FALSE;
}


GetIndexEx(struct environment *p_envVar,int nest_level,sbyte *pArgs)
{
    struct  IndexedElement Object;
    int     i;
    
    /* Get Index from nest_level */
    if ((NULL == pArgs) || (STRLEN(pArgs)==0))
    {   /* Remember that Macro_NestDepth could be -1 when REPEAT is in-active */
        if (nest_level > p_envVar->Macro_NestDepth) nest_level = p_envVar->Macro_NestDepth;
        if (nest_level <                         0) nest_level = 0;
        return(p_envVar->Macro_Index[nest_level]);
    }
    
    /* Get Index from RapidMark */
    Object.p_sdrObject = DB_GetSDR(pArgs);
    for (i=p_envVar->Macro_NestDepth;i>=0;i--)
    {
        if (NULL == p_envVar->p_MacroLstIndexedValues[i]) continue;
    
        if (NULL != pList_FindObject(p_envVar->p_MacroLstIndexedValues[i], &Object, MACRO_CompareIndexedValues))
        {
            return(p_envVar->Macro_Index[i]);       
        }
    }
    
        return(p_envVar->Macro_Index[0]);       

}
