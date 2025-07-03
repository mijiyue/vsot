
#include "webDuressAlarm.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "pfmRing.h"
#include "rc_database.h"
#include "dsskeyCommon.h"
#include "uString.h"
#include "webUnit.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC int32_t gWebDuressAlarmDsskeyIndex = 0;


STATIC bool_t duressAlarmPwdCheck(char *string)
{
    if (NULL==string || 0==strlen(string))
    {
        return TRUE;
    }
    else
    {
        while ('\0'!=*string && ((*string>='0' && *string<='9') || *string=='*'))
        {
            string++;
        }

        return ('\0'==*string) ? TRUE : FALSE;
    }
}



void webDuressAlarmPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_PWD, (char *)pOutputBuf);    
}

RLSTATUS webDuressAlarmPwdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char pwd[64] = {0};
    CgiLookup(pEnv, "DuressAlarmPwd_RW", pwd, 64);
    if (duressAlarmPwdCheck(pwd) == FALSE)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60011, NULL);
        return ERROR;
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_PWD, (char *)pInputBuf);
    return OK;
}

RLSTATUS webDuressAlarmSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    char  pValue[8];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';
    }
    return configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_MESSAGE, pValue);
}

void webDuressAlarmSendSmsRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char temp[FILE_NAME_LEN_MAX];

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_MESSAGE, temp);
    if (atoi(temp) == TRUE)
    {
        uStrSafeCopy((sbyte *)pOutputBuf,kMagicMarkupBufferSize, kVD_CheckBoxChecked);  
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';      
    }

    return;
}

RLSTATUS webDuressAlarmDsskeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    uStrToLower((char *)pInputBuf);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_DSSKEY, (char *)pInputBuf);
    return OK;
}

void webDuressAlarmDsskeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebDuressAlarmDsskeyIndex = 0;
}

void webDuressAlarmDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = dsskeySoftDsskeyGetNums();
    sprintf((char *)pOutputBuf, "%d", num);
}

void webDuressAlarmDsskeySelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char temp[FILE_NAME_LEN_MAX];
    char pValue[FILE_NAME_LEN_MAX];

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST, CONFIG_VSOT_DURESS_ALARM_DSSKEY, temp);

    snprintf(pValue, sizeof(pValue), "dsskey%d", gWebDuressAlarmDsskeyIndex+1);

    if(0 == strcmp("none", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }

    if (0 == strcmp(pValue, temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}

void webDuressAlarmDsskeyNameGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    sprintf((char *)pOutputBuf, "%d", (gWebDuressAlarmDsskeyIndex+1));
}

void webDuressAlarmDsskeyTabIndexPlusRead()
{
    gWebDuressAlarmDsskeyIndex++;
}




