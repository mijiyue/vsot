#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsDbApi.h"
#include "egsApi.h"
#include "imUtils.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "configItemDefine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *vsotEgsWebName = "vsot.egs.web";

STATIC bool_t egsPwdCheck(char *string)
{
    if (NULL==string || 0==strlen(string))
    {
        return FALSE;
    }
    
    while ('\0'!=*string && ((*string>='0' && *string<='9') || *string=='*'))
    {
        string++;
    }

    return ('\0'==*string) ? TRUE : FALSE;
}


STATIC egsProfileInfo_t gWebEgsProfileInfo;
STATIC int32_t gWebEgsProfileInfoIndex = -1;

extern void egsProfileRefresh(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebEgsProfileInfoIndex = -1;
}

extern void egsProfileTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int number = egsProfileListTotalGet();

    sprintf(pOutputBuf,"%d",number);
}

RLSTATUS egsProfileAdd(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    imTableExecResult_e result;
    egsProfileInfo_t info;
    char value[8];

    memset(&info, 0, sizeof(egsProfileInfo_t));
    CgiLookup(pEnv, "PeriodName_R", info.name, NAME_LEN_MAX);
    CgiLookup(pEnv, "Period_Repeat_Type_RW", value, 8);
    info.type = atoi(value);
    if (info.type == EGS_PROFILE_REPAT_WEEKLY)
    {
        CgiLookup(pEnv, "Period_wBox_sets_W", info.date, IM_EXTRA_DATA_LEN);
    }
    else if (info.type == EGS_PROFILE_REPAT_NONE || info.type == EGS_PROFILE_REPAT_MONTHLY)
    {
        CgiLookup(pEnv, "Period_mBox_sets_W", info.date, IM_EXTRA_DATA_LEN);
    }
    CgiLookup(pEnv, "Period_Start_Time_W", info.sTime, EGS_TIME_MAX_LEN);
    CgiLookup(pEnv, "Period_End_Time_W", info.eTime, EGS_TIME_MAX_LEN);
    info.issuingTime = time(NULL);
    result = egsProfileInfoAdd(&info);
    
    if (result != IM_TABLE_SUCCESS && result < 0)
    {
        VD_ERROR_ClearError("IP");
        if(result == IM_TABLE_NAME_EMPTY)
        {
            VD_ERROR_RegisterError("IP", -60005, NULL);
        }
        else if(result == IM_TABLE_NAME_EXIST)
        {
            VD_ERROR_RegisterError("IP", -60006, NULL);
        }
        else if(result == IM_TABLE_FULL)
        {
            VD_ERROR_RegisterError("IP", -60007, NULL);
        }
        else
        {
            VD_ERROR_RegisterError("IP", -60008, NULL);
        }
        return ERROR;
    }
    //egsCurProfileInfoPrint();
    return OK;
}

RLSTATUS egsProfileDel(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    egsProfileInfo_t info;
    char delArr[512];
    char arrList[EGS_PROFILE_LIST_NUMS_MAX][8];
    int32_t num;
    
    if (CgiLookup(pEnv, "PERIOD_DELETE_W", delArr, sizeof(delArr)) == OK)
    {
        num = uStrListGet(delArr, arrList, EGS_PROFILE_LIST_NUMS_MAX, 8, ';');
        while (num > 0)
        {
            egsProfileInfoDelById(atoi(arrList[num-1]));
            num--;
        }
    }
    
    return OK;
}

extern void egsProfileIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsProfileInfo.id);
}


extern void egsProfileTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsProfileInfo.type);
}

extern void egsProfileNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsProfileInfo.name);
}

extern void egsProfileDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsProfileInfo.date);
}

extern void egsProfileTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s-%s", gWebEgsProfileInfo.sTime, gWebEgsProfileInfo.eTime);
}

extern void egsProfileIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    imTimetoStr(timeStr, gWebEgsProfileInfo.issuingTime, 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsProfileAllNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    egsProfileInfo_t profileInfo;
    int number = egsProfileListTotalGet();
    int i=0, offset=0;
    
    while (i < number)
    {
        memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
        if (egsProfileInfoGetByIndex(i, &profileInfo) == IM_TABLE_SUCCESS)
        {
            offset += sprintf(pOutputBuf+offset, "%s;", profileInfo.name);
        }
        i++;
    }
}

extern void egsProfileSourceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if (gWebEgsProfileInfoIndex != index)
    {
        memset(&gWebEgsProfileInfo, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(index, &gWebEgsProfileInfo);
        gWebEgsProfileInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsProfileInfo.source);
}


#define EGS_PWD_PER_PAGE_NUM    10
STATIC int32_t gEgsPwdCurPageIndex = 1;
STATIC egsPwdInfo_t gWebEgsPwdInfo;
STATIC int32_t gWebEgsPwdInfoIndex = -1;

RLSTATUS egsPwdAdd(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    imTableExecResult_e result;
    egsPwdInfo_t info;
    char callNumber[EGS_ALLNUMBER_MAX_LEN];
    char value[8];
    int ck1=0,ck2=0;

    memset(&info, 0, sizeof(egsPwdInfo_t));
    CgiLookup(pEnv, "EgsPwdType", value, 8);
    info.type = atoi(value);
    CgiLookup(pEnv, "EgsPwdRelay1", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck1 = 1;
    }
    CgiLookup(pEnv, "EgsPwdRelay2", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck2 = 1;
    }
    if (ck1 && ck2)
    {
        info.relay = RELAY_ALL;
    }
    else if (ck2)
    {
        info.relay = RELAY_2;
    }

    if(0 == ck1 && 0 == ck2)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60012, NULL);
        return ERROR;
    }

    CgiLookup(pEnv, "EgsPwdMode", value, 8);
    info.status = atoi(value);
    CgiLookup(pEnv, "EgsPwdTimes", value, 8);
    info.times = atoi(value);
    CgiLookup(pEnv, "EgsPwdName", info.name, NAME_LEN_MAX);
    CgiLookup(pEnv, "EgsPwdPwd", info.pwd, EGS_LOCAL_PWD_MAX_LEN);
    if (egsPwdCheck(info.pwd) == FALSE)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60011, NULL);
        return ERROR;
    }
    CgiLookup(pEnv, "EgsPwdNumber", info.number, EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EgsPwdLocation", info.location, EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EgsPwdCallForward", callNumber, EGS_ALLNUMBER_MAX_LEN-EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EGS_PwdProfileSets_RW", info.profile, EGS_PROFILE_ARRAY_LEN);
    info.issuingTime = time(NULL);

    if (info.status == EGS_TABLE_PERIOD)
    {
        if (info.profile == NULL || 0 == strlen(info.profile))
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60017, NULL);
            return ERROR;
        }
    }
    
    if (callNumber && strlen(callNumber) != 0)
    {
    	if (strlen(info.number)!= 0)
    	{
    	    sprintf(info.number,"%s,%s", info.number, callNumber);
    	}
    	else
    	{
	    sprintf(info.number, "%s", callNumber);
    	}
    }
    result = egsPwdInfoAdd(&info);

    if (result == IM_TABLE_PWD_EMPTY)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60003, NULL);
        return ERROR;
    }
    else if (result == IM_TABLE_FULL)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60010, NULL);
        return ERROR;
    }

    if (result != IM_TABLE_SUCCESS && result < 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60004, NULL);
        return ERROR;
    }
    return OK;
}

RLSTATUS egsPwdChange(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{    
    egsPwdInfo_t info;
    char value[8];
    char* refld;
    int ck1=0,ck2=0;
    char callNumber[EGS_ALLNUMBER_MAX_LEN];
    imTableExecResult_e result;

    memset(&info, 0, sizeof(egsPwdInfo_t));

    CgiLookup(pEnv, "EgsPwdId", value, 8);
    info.id = atoi(value);

    refld = egsPwdRefldGetById(info.id);
    if (refld != NULL)
    {
        sprintf (info.refId, "%s", refld);
    }
    
    CgiLookup(pEnv, "EgsPwdType", value, 8);
    info.type = atoi(value);
    CgiLookup(pEnv, "EgsPwdRelay1", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck1 = 1;
    }
    CgiLookup(pEnv, "EgsPwdRelay2", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck2 = 1;
    }
    if (ck1 && ck2)
    {
        info.relay = RELAY_ALL;
    }
    else if (ck2)
    {
        info.relay = RELAY_2;
    }
    CgiLookup(pEnv, "EgsPwdMode", value, 8);
    info.status = atoi(value);
    CgiLookup(pEnv, "EgsPwdTimes", value, 8);
    info.times = atoi(value);
    CgiLookup(pEnv, "EgsPwdName", info.name, NAME_LEN_MAX);
    CgiLookup(pEnv, "EgsPwdPwd", info.pwd, EGS_LOCAL_PWD_MAX_LEN);
    CgiLookup(pEnv, "EgsPwdNumber", info.number, EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EgsPwdLocation", info.location, EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EgsPwdCallForward", callNumber, EGS_ALLNUMBER_MAX_LEN-EGS_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EGS_PwdProfileSets_RW", info.profile, EGS_PROFILE_ARRAY_LEN);
    info.issuingTime = time(NULL);

    if (info.status == EGS_TABLE_PERIOD)
    {
        if (info.profile == NULL || 0 == strlen(info.profile))
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60017, NULL);
            return ERROR;
        }
    }
    
    if (callNumber && strlen(callNumber) != 0)
    {
    	if (strlen(info.number)!= 0)
    	{
    	    sprintf(info.number,"%s,%s", info.number, callNumber);
    	}
    	else
    	{
	    sprintf(info.number, "%s", callNumber);
    	}
    }
    result = egsPwdInfoSetById(&info, info.id);
    if (result != IM_TABLE_SUCCESS)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60001, NULL);
        return ERROR;
    }
    return OK;
}


RLSTATUS egsPwdDel(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    egsProfileInfo_t info;
    char delArr[128];
    char arrList[EGS_PWD_PER_PAGE_NUM][8];
    int32_t num;

    if (CgiLookup(pEnv, "Egs_PwdCheckBox_Sets", delArr, sizeof(delArr)) == OK)
    {
        num = uStrListGet(delArr, arrList, EGS_PWD_PER_PAGE_NUM, 8, ';');
        while (num > 0)
        {
            egsPwdInfoDelById(atoi(arrList[num-1]));
            num--;
        }
    }
    
    return OK;
}


extern void egsPwdRefresh(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebEgsPwdInfoIndex = -1;
}

void egsPwdTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsPwdListTotalGet());
}

STATIC int32_t egsPwdPageNumGet()
{
    int32_t totalNum = egsPwdListTotalGet();
    int32_t pageNum = 1;

    if (totalNum > 0)
    {
        if (totalNum%EGS_PWD_PER_PAGE_NUM == 0)
        {
            pageNum = totalNum/EGS_PWD_PER_PAGE_NUM;
        }
        else
        {
            pageNum = (totalNum/EGS_PWD_PER_PAGE_NUM)+1;
        }
    }
    return pageNum;
}


void egsPwdPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsPwdPageNumGet());
}

void egsPwdPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t totalNum = egsPwdListTotalGet();
    int32_t pageNum = 1;

    if (gEgsPwdCurPageIndex > egsPwdPageNumGet())
    {
        gEgsPwdCurPageIndex = 1;
    }
    sprintf(pOutputBuf,"%d",gEgsPwdCurPageIndex);
}

RLSTATUS egsPwdPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (atoi(pInputBuf) > egsPwdPageNumGet())
    {
        return ERROR;
    }
    gEgsPwdCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void egsPwdTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber = egsPwdListTotalGet();

    if (logNumber > EGS_PWD_PER_PAGE_NUM)
    {
        if ((logNumber-(gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM) < EGS_PWD_PER_PAGE_NUM)
        {
            logNumber = (logNumber-(gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM);
        }
        else
        {
            logNumber = EGS_PWD_PER_PAGE_NUM;
        }

    }
    sprintf(pOutputBuf,"%d",logNumber);
}

extern void egsPwdIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.id);
}

extern void egsPwdTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.type);
}

extern void egsPwdRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.relay+1);
}

extern void egsPwdModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.status);
}

extern void egsPwdTimesRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.times);
}


extern void egsPwdNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsPwdInfo.name);
}

extern void egsPwdLocationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsPwdInfo.location);
}


extern void egsPwdPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsPwdInfo.pwd);
}


extern void egsPwdNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    char allNumber[EGS_ALLNUMBER_MAX_LEN] = { 0 }; 
    char *number;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
   
    if (strchr(gWebEgsPwdInfo.number, ',') != NULL)
    {
    	strcpy(allNumber, gWebEgsPwdInfo.number); 
	number = strtok(allNumber, ",");
	sprintf(pOutputBuf, "%s", number);
    }
    else
    {
	sprintf(pOutputBuf, "%s", gWebEgsPwdInfo.number);
    }
}

extern void egsPwdCallForwardRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    char *number;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }

   	logDebug(vsotEgsWebName, "%s: %s", __FUNCTION__, gWebEgsPwdInfo.number);
    if (strchr(gWebEgsPwdInfo.number, ',') != NULL)
    {
	number = strchr(gWebEgsPwdInfo.number, ',') + 1;
	sprintf(pOutputBuf, "%s", number);
    }
    else 
    {
   	sprintf(pOutputBuf, "");
    }
}


extern void egsPwdProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsPwdInfo.profile);
}

extern void egsPwdIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    imTimetoStr(timeStr, gWebEgsPwdInfo.issuingTime, 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsPwdSourceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsPwdCurPageIndex < 1 || egsPwdListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsPwdCurPageIndex-1)*EGS_PWD_PER_PAGE_NUM;
    if (gWebEgsPwdInfoIndex != index)
    {
        memset(&gWebEgsPwdInfo, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(index, &gWebEgsPwdInfo);
        gWebEgsPwdInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsPwdInfo.source);
}


#define EGS_CARD_PER_PAGE_NUM    10
STATIC int32_t gEgsCardCurPageIndex = 1;
STATIC egsCardInfo_t gWebEgsCardInfo;
STATIC int32_t gWebEgsCardInfoIndex = -1;

RLSTATUS egsCardAdd(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    imTableExecResult_e result;
    egsCardInfo_t info;
    char value[8];
    int ck1=0,ck2=0;

    memset(&info, 0, sizeof(egsCardInfo_t));
    CgiLookup(pEnv, "EgsCardType", value, 8);
    info.type = atoi(value);
    CgiLookup(pEnv, "EgsCardRelay1", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck1 = 1;
    }
    CgiLookup(pEnv, "EgsCardRelay2", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck2 = 1;
    }
    if (ck1 && ck2)
    {
        info.relay = RELAY_ALL;
    }
    else if (ck2)
    {
        info.relay = RELAY_2;
    }

    if(0 == ck1 && 0 == ck2)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60012, NULL);
        return ERROR;
    }

    CgiLookup(pEnv, "EgsCardMode", value, 8);
    info.status = atoi(value);
    CgiLookup(pEnv, "EgsCardTimes", value, 8);
    info.times = atoi(value);
    CgiLookup(pEnv, "EgsCardName", info.name, NAME_LEN_MAX);
    CgiLookup(pEnv, "EgsCardNumber", info.cardId, EGS_CARD_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EGS_CardProfileSets_RW", info.profile, EGS_PROFILE_ARRAY_LEN);
    info.issuingTime = time(NULL);

    if (info.status == EGS_TABLE_PERIOD)
    {
        if (info.profile == NULL || 0 == strlen(info.profile))
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60017, NULL);
            return ERROR;
        }
    }
    
    result = egsCardInfoAdd(&info);

    if(result == IM_TABLE_CARD_EMPTY)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60001, NULL);
        return ERROR;
    }
    else if (result == IM_TABLE_FULL)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60009, NULL);
        return ERROR;
    }

    if (result != IM_TABLE_SUCCESS && result < 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60002, NULL);
        return ERROR;
    }
    return OK;
}

RLSTATUS egsCardChange(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{    
    imTableExecResult_e result;
    egsCardInfo_t info;
    char value[8];
    int ck1=0,ck2=0;

    memset(&info, 0, sizeof(egsCardInfo_t));

    CgiLookup(pEnv, "EgsCardId", value, 8);
    info.id = atoi(value);
    
    CgiLookup(pEnv, "EgsCardType", value, 8);
    info.type = atoi(value);
    CgiLookup(pEnv, "EgsCardRelay1", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck1 = 1;
    }
    CgiLookup(pEnv, "EgsCardRelay2", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        ck2 = 1;
    }
    if (ck1 && ck2)
    {
        info.relay = RELAY_ALL;
    }
    else if (ck2)
    {
        info.relay = RELAY_2;
    }
    CgiLookup(pEnv, "EgsCardMode", value, 8);
    info.status = atoi(value);
    CgiLookup(pEnv, "EgsCardTimes", value, 8);
    info.times = atoi(value);
    CgiLookup(pEnv, "EgsCardName", info.name, NAME_LEN_MAX);
    CgiLookup(pEnv, "EgsCardNumber", info.cardId, EGS_CARD_NUMBER_MAX_LEN);
    CgiLookup(pEnv, "EGS_CardProfileSets_RW", info.profile, EGS_PROFILE_ARRAY_LEN);
    info.issuingTime = time(NULL);
    
    if (info.status == EGS_TABLE_PERIOD)
    {
        if (info.profile == NULL || 0 == strlen(info.profile))
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60017, NULL);
            return ERROR;
        }
    }
    
    result = egsCardInfoSetById(&info, info.id);
    if (result != IM_TABLE_SUCCESS)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60003, NULL);
        return ERROR;
    }
    return OK;
}


RLSTATUS egsCardDel(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    egsProfileInfo_t info;
    char delArr[128];
    char arrList[EGS_CARD_PER_PAGE_NUM][8];
    int32_t num;

    if (CgiLookup(pEnv, "Egs_CardCheckBox_Sets", delArr, sizeof(delArr)) == OK)
    {
        num = uStrListGet(delArr, arrList, EGS_CARD_PER_PAGE_NUM, 8, ';');
        while (num > 0)
        {
            egsCardInfoDelById(atoi(arrList[num-1]));
            num--;
        }
    }
    
    return OK;
}

STATIC int32_t egsCardPageNumGet()
{
    int32_t totalNum = egsCardListTotalGet();
    int32_t pageNum = 1;

    if (totalNum > 0)
    {
        if (totalNum%EGS_CARD_PER_PAGE_NUM == 0)
        {
            pageNum = totalNum/EGS_CARD_PER_PAGE_NUM;
        }
        else
        {
            pageNum = (totalNum/EGS_CARD_PER_PAGE_NUM)+1;
        }
    }
    return pageNum;
}

extern void egsCardRefresh(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebEgsCardInfoIndex = -1;
}

void egsCardTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsCardListTotalGet());
}

void egsCardPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsCardPageNumGet());
}

void egsCardPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t totalNum = egsCardListTotalGet();
    int32_t pageNum = 1;

    if (gEgsCardCurPageIndex > egsCardPageNumGet())
    {
        gEgsCardCurPageIndex = 1;
    }
    sprintf(pOutputBuf,"%d",gEgsCardCurPageIndex);
}

RLSTATUS egsCardPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (atoi(pInputBuf) > egsCardPageNumGet())
    {
        return ERROR;
    }
    gEgsCardCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void egsCardTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber = egsCardListTotalGet();

    if (logNumber > EGS_CARD_PER_PAGE_NUM)
    {
        if ((logNumber-(gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM) < EGS_CARD_PER_PAGE_NUM)
        {
            logNumber = (logNumber-(gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM);
        }
        else
        {
            logNumber = EGS_CARD_PER_PAGE_NUM;
        }

    }
    sprintf(pOutputBuf,"%d",logNumber);
}

extern void egsCardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.id);
}

extern void egsCardTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.type);
}

extern void egsCardRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.relay+1);
}

extern void egsCardModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.status);
}

extern void egsCardTimesRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.times);
}


extern void egsCardNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsCardInfo.name);
}

extern void egsCardNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsCardInfo.cardId);
}

extern void egsCardProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsCardInfo.profile);
}

extern void egsCardIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    imTimetoStr(timeStr, gWebEgsCardInfo.issuingTime, 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsCardSourceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsCardCurPageIndex < 1 || egsCardListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsCardCurPageIndex-1)*EGS_CARD_PER_PAGE_NUM;
    if (gWebEgsCardInfoIndex != index)
    {
        memset(&gWebEgsCardInfo, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(index, &gWebEgsCardInfo);
        gWebEgsCardInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsCardInfo.source);
}


void egsRelay1ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigRelaySwitchModeGet(RELAY_1))
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsRelay1ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigRelaySwitchModeSet(RELAY_1, atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY1_SWITCH_MODE, pInputBuf);
    return OK;
}

void egsRelay2ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigRelaySwitchModeGet(RELAY_2))
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsRelay2ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigRelaySwitchModeSet(RELAY_2, atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY2_SWITCH_MODE, pInputBuf);
    return OK;
}


void egsRelay1DutationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",outputConfigGetOutputDuration(RELAY_1));
}

RLSTATUS egsRelay1DutationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, 1, CONFIG_VSOT_OUTPUT_DURATION);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60013, NULL);
        return ERROR;
    }

    return OK;
}

void egsRelay2DutationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",outputConfigGetOutputDuration(RELAY_2));
}

RLSTATUS egsRelay2DutationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, 2, CONFIG_VSOT_OUTPUT_DURATION);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60013, NULL);
        return ERROR;
    }
    return OK;
}

void egsRelay2FollowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigRelay2FollowModeGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsRelay2FollowWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigRelay2FollowModeSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY2_FOLLOW, pInputBuf);
    return OK;
}

void egsRelay2DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsConfigRelay2DelayTimeGet());
}

RLSTATUS egsRelay2DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigRelay2DelayTimeSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY2_DELAY, pInputBuf);
    return OK;
}

void egsRfidFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigRfidFormatGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsRfidFormatWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigRfidFormatSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RFID_FORMAT, pInputBuf);
    return OK;
}

void egsWiegandFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigWiegandFormatGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsWiegandFormatWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigWiegandFormatSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_WIEGAND_FORMAT, pInputBuf);
    return OK;
}

void egsRelayOpenCardRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (1 == egsConfigCardReaderEnableGet())
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

void egsRelayOpenPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (1 == egsConfigPwdEnableGet())
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS egsRelayOpenModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[8];
    char mode[FILE_NAME_LEN_MAX];
    int offset = 0;

    memset(value, 0, sizeof(value));
    memset(mode, 0, sizeof(mode));
    CgiLookup(pEnv, "EgsRelayOpenCard", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        offset = uStrSafeCopy(mode, FILE_NAME_LEN_MAX, "card;");
    }
    
    CgiLookup(pEnv, "EgsRelayOpenPwd", value, 8);
    if (0 == STRCMP((sbyte *)value, kVD_CheckBoxOn))
    {
        uStrSafeCat(mode, FILE_NAME_LEN_MAX, "pwd;");
    }
    
    //egsConfigRelayOpenModeSet(mode);
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY_OPEN_MODE, mode);

    return OK;
}

void egsCardReaderModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];
    int32_t egsStatus = egsStatusGet();
    int32_t mode = 0;

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';
        if (egsStatus == EGS_STATUS_CARD_ADD)
        {
            mode = 1;
        }
        else if (egsStatus == EGS_STATUS_CARD_DEL)
        {
            mode = 2;
        }
        if (receivedOption == mode)
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsCardReaderModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t egsStatus = egsStatusGet();
    int32_t mode = atoi(pInputBuf);
    int32_t update = 0;
    
    if (mode == 0)
    {
        if (egsStatus==EGS_STATUS_CARD_ADD || egsStatus==EGS_STATUS_CARD_DEL)
        {
            update = 1;
            mode = EGS_STATUS_NORMAL;
        }
    }
    else if (mode == 1)
    {
        if (egsStatus==EGS_STATUS_CARD_DEL || egsStatus==EGS_STATUS_NORMAL)
        {
            update = 1;
            mode = EGS_STATUS_CARD_ADD;
        }
    }
    else if (mode == 2)
    {
        if (egsStatus==EGS_STATUS_CARD_ADD || egsStatus==EGS_STATUS_NORMAL)
        {
            update = 1;
            mode = EGS_STATUS_CARD_DEL;
        }
    }
    if (update)
    {
        egsInformStatusUpdate(mode);
    }
    return OK;
}



void egsWiegandModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigWiegandModeGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsWiegandModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigWiegandModeSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_WIEGAND_MODE, pInputBuf);
    return OK;
}

void egsWiegandBitsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigWiegandBitsGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsWiegandBitsWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_WIEGAND_BITS, pInputBuf);
    return OK;
}

void egsWiegandParityCheckRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigWiegandParityGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsWiegandParityCheckWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_WIEGAND_PARITY_CHECK, pInputBuf);
    return OK;
}

void egsWiegandPwdOutputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigWiegandPwdOutputGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsWiegandPwdOutputWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_WIEGAND_PWD_OUTPUT, pInputBuf);
    return OK;
}

void egsPhantomPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (1 == egsConfigPhantomPwdGet())
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS egsPhantomPwdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        //egsConfigPhantomPwdSet(1);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_PHANTOM_PWD, "1");
    }
    else
    {
        //egsConfigPhantomPwdSet(0);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_PHANTOM_PWD, "0");
    }
    return OK;
}

void egsKeypadModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == egsConfigKeypadModeGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS egsKeypadModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigKeypadModeSet(atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_KEYPAD_DIAL_MODE, pInputBuf);
    return OK;
}


void egsEnableDoorSensor1Read(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (egsConfigEnableDoorSensorGet(RELAY_1))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS egsEnableDoorSensor1Write(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        //egsConfigEnableDoorSensorSet(RELAY_1, 1);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR1, "1");
    }
    else
    {
        //egsConfigEnableDoorSensorSet(RELAY_1, 0);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR1, "0");
    }
    
    return OK;
}

void egsEnableDoorSensor2Read(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (egsConfigEnableDoorSensorGet(RELAY_2))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS egsEnableDoorSensor2Write(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        //egsConfigEnableDoorSensorSet(RELAY_2, 1);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR2, "1");
    }
    else
    {
        //egsConfigEnableDoorSensorSet(RELAY_2, 0);
        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR2, "0");
    }
    return OK;
}

void egsDoorSensor1DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsConfigDoorSensorDelayGet(RELAY_1));
}

RLSTATUS egsDoorSensor1DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigDoorSensorDelaySet(RELAY_1, atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_SENSOR1_DELAY, pInputBuf);
    return OK;
}

void egsDoorSensor2DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsConfigDoorSensorDelayGet(RELAY_2));
}

RLSTATUS egsDoorSensor2DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    //egsConfigDoorSensorDelaySet(RELAY_2, atoi(pInputBuf));
    configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_SENSOR2_DELAY, pInputBuf);
    return OK;
}

void egsRelay1StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsRelayStatus(RELAY_1));
}

void egsRelay2StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsRelayStatus(RELAY_2));
}

void egsDoorSensor1StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsDoorSensorStatus(RELAY_1));
}

void egsDoorSensor2StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsDoorSensorStatus(RELAY_2));
}


RLSTATUS egsRelayCtrlWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t relay = atoi(pInputBuf);
    int32_t action;
    char value[40];
    egsRelayOpenInfo_t openInfo;
    sockIpAddr_t ipAddr;
    char ipStr[SOCK_IP_MAX_LEN];

    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    CgiLookup(pEnv, "EgsRelayAction", value, 40);
    action = atoi(value);
    CgiLookup(pEnv, "EgsRelayOpenMode", value, 40);
    openInfo.isAlways = atoi(value);
    openInfo.result = RELAY_OPEN_SUCCESS;
    openInfo.type = RELAY_OPEN_TYPE_WEB;
    openInfo.relayIndex = relay;
    OS_SPECIFIC_GET_ADDR(pEnv, &ipAddr);
    sockIpAddrNtop(&ipAddr, ipStr, sizeof(ipStr));
    uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, ipStr);
    if (action == 1)/*open*/
    {
        egsInformRelayOpen(&openInfo);
    }
    else
    {
        egsInformRelayClose(&openInfo);
    }
    return OK;
}




/*******************************************  common  *************************************/
RLSTATUS egsDefaultLoadWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char returnPage[40];
    if(OK == CgiLookup(pEnv, "ReturnPage", returnPage, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, returnPage);
    }
    return OK;
}

RLSTATUS egsDefaultAddWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];

    if (CgiLookup(pEnv, "PeriodName_R", value, 40) == OK)
    {
        return egsProfileAdd(pEnv, pObject, pInputBuf, pArgs);
    }
    else if (CgiLookup(pEnv, "EgsPwdType", value, 40) == OK)
    {
        return egsPwdAdd(pEnv, pObject, pInputBuf, pArgs);
    }
    else if (CgiLookup(pEnv, "EgsCardType", value, 40) == OK)
    {
        return egsCardAdd(pEnv, pObject, pInputBuf, pArgs);
    }
    
    if(OK == CgiLookup(pEnv, "ReturnPage", value, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, value);
    }
    return OK;
}

RLSTATUS egsDefaultDeleteWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];

    if (CgiLookup(pEnv, "PERIOD_DELETE_W", value, 40) == OK)
    {
        egsProfileDel(pEnv, pObject, pInputBuf, pArgs);
    }
    else if (CgiLookup(pEnv, "Egs_PwdCheckBox_Sets", value, 40) == OK)
    {
        egsPwdDel(pEnv, pObject, pInputBuf, pArgs);
    }
    else if (CgiLookup(pEnv, "Egs_CardCheckBox_Sets", value, 40) == OK)
    {
        egsCardDel(pEnv, pObject, pInputBuf, pArgs);
    }

    if(OK == CgiLookup(pEnv, "ReturnPage", value, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, value);
    }
    return OK;
}

RLSTATUS egsDefaultDeleteAllWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];

    if (strcmp(pInputBuf, "EgsPwdDelete")==0)
    {
        egsPwdInfoDelAll();
        gWebEgsPwdInfoIndex = -1;
    }
    else if (strcmp(pInputBuf, "EgsCardDelete")==0)
    {
        egsCardInfoDelAll();
        gWebEgsCardInfoIndex = -1;
    }

    if(OK == CgiLookup(pEnv, "ReturnPage", value, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, value);
    }
    return OK;
}


RLSTATUS egsDefaultModifyWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];
    if (OK == CgiLookup(pEnv, "EgsPwdType", value, 40))
    {
        egsPwdChange(pEnv, pObject, pInputBuf, pArgs);
    }
    else if (OK == CgiLookup(pEnv, "EgsCardType", value, 40))
    {
        egsCardChange(pEnv, pObject, pInputBuf, pArgs);
    }

    if(OK == CgiLookup(pEnv, "ReturnPage", value, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, value);
    }
    return OK;
}

extern void ReadListUpdateMode(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{        
    char value[20] = {0};
    char pTempString[32] = {0};

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        *((sbyte *)pOutputBuf) = '\0';
        configItemValueGetWithLen(CONFIG_MODULE_MT, "", CONFIG_MT_CONTACT_UPDATE_MODE, value, sizeof(value));
        if (0 == strcmp(value, pTempString))
        {
            uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
        }
    }
}

extern RLSTATUS WriteListUpdateMode(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    return configItemValueSet(CONFIG_MODULE_MT, "", CONFIG_MT_CONTACT_UPDATE_MODE, pInputBuf);
}

void relayLogServerTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t type = 0;

    type = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_TYPE);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == type)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS relayLogServerTypeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_TYPE, pInputBuf);
    return OK;
}

void relayLogServerAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        return;
    }
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_ADDR, (char *)pOutputBuf, kMagicMarkupBufferSize); 
}

RLSTATUS relayLogServerAddrWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_ADDR, pInputBuf);
    return OK;
}

void relayLogServerPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{

    int32_t port = 0;
    port = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_PORT);

    sprintf((char *)pOutputBuf, "%d", port);
}

RLSTATUS relayLogServerPortWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_PORT, pInputBuf);
    return OK;
}

void relayLogServerInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        return;
    }

    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_INFO, (char *)pOutputBuf, kMagicMarkupBufferSize); 
}

RLSTATUS relayLogServerInfoWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_INFO, pInputBuf);
    return OK;
}

void relayLogExportEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t enable = 0;

    enable = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE);
    if (TRUE == enable)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }

}

RLSTATUS relayLogExportEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int8_t pValue[8];
    memset(pValue, 0, sizeof(pValue));
    
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        sprintf(pValue, "%s", "1");
    }
    else
    {
        sprintf(pValue, "%s", "0");
    }

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE, pValue);
    return OK;
}

/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsWebModuleInit()
{   
    printf("->  %s ========================================\n", __FUNCTION__);
    /*EGS*/
    DB_CreateEntry("EgsDefaultLoad", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultLoadWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultAdd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultAddWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultDelete", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultDeleteWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultDeleteAll", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultDeleteAllWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultModify", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultModifyWrite, NULL, 0);
    DB_CreateEntry("SYS_LIST_UPDATE_MODE_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadListUpdateMode, WriteListUpdateMode, NULL, 0);
    
    /*time profile*/
    DB_CreateEntry("EGS_ProfileRefresh_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileRefresh, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileDate_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileDateRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileEffTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileIssTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileIssTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileAllName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileAllNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileSource_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileSourceRead, NULL, NULL, 0);
    /*pwd*/
    DB_CreateEntry("EGS_PwdRefresh_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdRefresh, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdPageIndexRead, egsPwdPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_PwdTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdMode_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdModeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdTimes_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTimesRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdLocation_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdLocationRead, NULL, NULL, 0);  
    DB_CreateEntry("EGS_PwdCallForward_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdCallForwardRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPwd_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdPwdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdNumber_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdNumberRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPeriod_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdProfileRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdIssuing_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdIssTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdSource_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdSourceRead, NULL, NULL, 0);
    /*Card*/
    DB_CreateEntry("EGS_CardRefresh_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardRefresh, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardPageIndexRead, egsCardPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_CardTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardMode_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardModeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardTimes_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTimesRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardNumber_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardNumberRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPeriod_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardProfileRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardIssuing_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardIssTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardSource_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardSourceRead, NULL, NULL, 0);

    /*Feature*/
    DB_CreateEntry("EgsRelay1Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1ModeRead, egsRelay1ModeWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2ModeRead, egsRelay2ModeWrite, NULL, 0);
    DB_CreateEntry("EgsRelay1Duration", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1DutationRead, egsRelay1DutationWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2Duration", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2DutationRead, egsRelay2DutationWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2FollowMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2FollowRead, egsRelay2FollowWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2DelayTime", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2DelayRead, egsRelay2DelayWrite, NULL, 0);
    DB_CreateEntry("EgsRfidFormat", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRfidFormatRead, egsRfidFormatWrite, NULL, 0);   
    DB_CreateEntry("EgsWiegandFormat", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandFormatRead, egsWiegandFormatWrite, NULL, 0);
    DB_CreateEntry("EgsWiegandMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandModeRead, egsWiegandModeWrite, NULL, 0);
    DB_CreateEntry("EgsWiegandBits", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandBitsRead, egsWiegandBitsWrite, NULL, 0);
    DB_CreateEntry("EgsWiegandParityCheck", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandParityCheckRead, egsWiegandParityCheckWrite, NULL, 0);
    DB_CreateEntry("EgsWiegandPwdOutput", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandPwdOutputRead, egsWiegandPwdOutputWrite, NULL, 0);
    DB_CreateEntry("EgsPhantomPwd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPhantomPwdRead, egsPhantomPwdWrite, NULL, 0);
    DB_CreateEntry("EgsRelayOpenCard", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelayOpenCardRead, egsRelayOpenModeWrite, NULL, 0);
    DB_CreateEntry("EgsRelayOpenPwd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelayOpenPwdRead, NULL, NULL, 0);
    DB_CreateEntry("EgsCardReaderMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardReaderModeRead, egsCardReaderModeWrite, NULL, 0);
    DB_CreateEntry("EgsKeypadMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsKeypadModeRead, egsKeypadModeWrite, NULL, 0);

    DB_CreateEntry("EgsDoorSensor1Enable", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsEnableDoorSensor1Read, egsEnableDoorSensor1Write, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Enable", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsEnableDoorSensor2Read, egsEnableDoorSensor2Write, NULL, 0);
    DB_CreateEntry("EgsDoorSensor1Delay", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor1DelayRead, egsDoorSensor1DelayWrite, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Delay", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor2DelayRead, egsDoorSensor2DelayWrite, NULL, 0);

    DB_CreateEntry("EgsRelay1Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsRelay2Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsDoorSensor1Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor1StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor2StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsRelaySelect", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsRelayCtrlWrite, NULL, 0);

    DB_CreateEntry("RelayLogServerAddr", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, relayLogServerAddrRead, relayLogServerAddrWrite, NULL, 0);
    DB_CreateEntry("RelayLogServerPort", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, relayLogServerPortRead, relayLogServerPortWrite, NULL, 0);
    DB_CreateEntry("RelayLogServerType", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, relayLogServerTypeRead, relayLogServerTypeWrite, NULL, 0);
    DB_CreateEntry("RelayLogServerInfo", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, relayLogServerInfoRead, relayLogServerInfoWrite, NULL, 0);
    DB_CreateEntry("RelayLogExportEnable", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, relayLogExportEnableRead, relayLogExportEnableWrite, NULL, 0);
    return OK;
}
