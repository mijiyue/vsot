#include "bcastWeb.h"
#include "bcastConfig.h"
#include "vSotConfigItem.h"
#include "rc_database.h"
#include "pfmRing.h"
#include "vSotBaseDefs.h"
#include "storageApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "configApi.h"

STATIC char *bcastWebLogName = "vsot.web.broadcast";

STATIC int32_t gBcastDestListIndex = 0;
STATIC int32_t gBcastPatternListIndex = 0;
STATIC int32_t gBcastAddrNumber = 0;
STATIC int32_t curBcastSipIndex = 0;
STATIC int32_t bcastSipAddrListIndex = 0;
STATIC int32_t bcastSipAddrIndex = 0;
STATIC int32_t bcastSipPatternIndex = 0;
STATIC int32_t bcastSipRingTypeIndex = 0;
STATIC int32_t gBcastCommandListIndex = 0;
STATIC int32_t gbcastCommandDestIndex = 0;
STATIC int32_t gbcastCommandPatternIndex = 0;
STATIC int32_t gbcastCommandRingTypeIndex = 0;
STATIC int32_t bcastLineInDestListIndex = 0;
STATIC int32_t bcastLineInRingTypeIndex = 0;
STATIC int32_t bcastTPRingTypeIndex = 0;
STATIC ulist_t *gBcastRingAudioFileList = NULL;
static int32_t gBcastTimePlanListIndex = 0;
STATIC int32_t gBcastTimePlanPauseListIndex = 0;
STATIC int32_t bcastTPDestListIndex = 0;
STATIC int32_t bcastTPPatternListIndex = 0;
static int currentBcastPatternIndex = 1;
STATIC int32_t bcastKeyDestListIndex = 0;
STATIC int32_t bcastKeyPatternIndex = 0;
STATIC int32_t bcastKeyRingTypeIndex = 0;
STATIC int32_t currentIndex = 0;

static bcastTimePlanConf_t *timePlanConfig = NULL;
static bcastTimePlanPauseConfig_t *timePlanPauseConfig = NULL;

#define kVD_SelectedString          "SELECTED"
#define kVD_CheckBoxOn              "ON"
#define kVD_CheckBoxChecked         "CHECKED"

extern void bcastLineInSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t supportLineIn = FALSE;

    supportLineIn = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_LINE_IN);
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", supportLineIn);
}

ulist_t *bcastUpgradeRingFileListGet(void)
{
    ulist_t *fileList = NULL;

    fileList = uListInit(FALSE);
    if (NULL == fileList)
    {
        return NULL;
    }

    sIoctl(SDEV_ETC_USER_RING_NAME, "*", STORAGE_IOCTL_FILE_LIST_GET, (addr_t)fileList);

    return fileList;
}

extern void bcastDestTblInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastDestListIndex = 0;
}

extern void bcastDestNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
    vSotInfo(bcastWebLogName, "%s: bacst dest num = %s!\n", __FUNCTION__,(char *)pOutputBuf);
}

extern void bcastDestReadIndexShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gBcastDestListIndex+1);
}

extern void bcastDestReadNameShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, gBcastDestListIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

extern RLSTATUS bcastDestWriteNameShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int index = -1;
	sbyte   pTempString[32];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    memset(pTempString, 0, sizeof(pTempString));
	if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
	{
		index = ATOI( pTempString );
	}
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, index, CONFIG_BCAST_DEST_NAME);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName,pInputBuf);
    return OK;
}

extern void bcastDestReadAddrShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, gBcastDestListIndex+1, CONFIG_BCAST_DEST_ADDR);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

STATIC status_t bcastDestCheckAddr(char *mcastAddr)
{
    char *pColon = NULL;
    int addrNumber;
    char *tmp =NULL;
    int32_t i = 0;

    pColon = strtok_r(mcastAddr, ".", &tmp);
    while(pColon)
    {
        addrNumber = atoi(pColon);
        if(i == 0)
        {
            if(224 > addrNumber || 239 < addrNumber)
            {
                return ERROR;
            }
        }
        else
        {
            if(0 > addrNumber || 255 < addrNumber)
            {
                return ERROR;
            }
        }
        i++;
        pColon = strtok_r(NULL, ".", &tmp);
    }
    return OK;
}

extern RLSTATUS bcastDestWriteAddrShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int index = -1;
    sbyte pTempString[32];
    char itemName[40];
    char value[40];
    memset(itemName, 0, sizeof(itemName));
    memset(pTempString, 0, sizeof(pTempString));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = ATOI( pTempString );
    }
    snprintf(value,sizeof(value),"%s",(char *)pInputBuf);
    if(0 != strlen(value) && FALSE == sockIsValidAddr(value))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60102, NULL);
        return ERROR;
    }

    if(0 != strlen(value) && ERROR == bcastDestCheckAddr(value))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60102, NULL);
        return ERROR;
    }
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, index, CONFIG_BCAST_DEST_ADDR);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, (char *)pInputBuf);

    return OK;
}

extern void bcastDestReadPortShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, gBcastDestListIndex+1, CONFIG_BCAST_DEST_PORT);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

extern RLSTATUS bcastDestWritePortShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int index = -1;
    sbyte pTempString[32];
    char itemName[40];
    char value[40];

    memset(itemName, 0, sizeof(itemName));
    memset(pTempString, 0, sizeof(pTempString));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = ATOI( pTempString );
    }
    snprintf(value,sizeof(value),"%s",(char *)pInputBuf);
    if(0 > atoi(value) || 65535 < atoi(value))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -7002, NULL);
        return ERROR;
    }
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, index, CONFIG_BCAST_DEST_PORT);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, value);
    return OK;
}

RLSTATUS bcastDestWriteCodecShow(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 1;
    sbyte pTempString[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_DEST_PREFIX, index, CONFIG_BCAST_DEST_CODEC);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastDestCodecNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    sbyte   pTempString[32];
    char itemValue[16];
    char itemName[40];

    memset(itemValue, 0, sizeof(itemValue));
    memset(itemName, 0, sizeof(itemName));
    
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, gBcastDestListIndex+1, CONFIG_BCAST_DEST_CODEC);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, itemValue);
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(itemValue))
         uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

extern void bcastDestReadTabIndexPlus()
{
	gBcastDestListIndex++;
}

/****                       pattern                               *******/
void bcastPatternNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    memset(itemName, 0 ,sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_RULE_PREFIX, currentBcastPatternIndex, CONFIG_BCAST_RULE_NAME);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastPatternNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0 ,sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_RULE_PREFIX, currentBcastPatternIndex, CONFIG_BCAST_RULE_NAME);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, pInputBuf);
}

RLSTATUS bcastPatternRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_RULE_PREFIX, currentBcastPatternIndex, CONFIG_BCAST_RULE_RINGNAME);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, pInputBuf);
    return OK;
}

void bcastPatternRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, currentBcastPatternIndex, CONFIG_BCAST_RULE_RINGNAME);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, (char *)pOutputBuf);
}

void bcastPatternTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastPatternListIndex = 0;
}

void bcastPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_PATTERN_NUMS_MAX);
}

void bcastPatternReadIndexShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gBcastPatternListIndex+1);
}

extern RLSTATUS bcastPatternIndexWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    currentBcastPatternIndex = atoi(pInputBuf);
}
void bcastPatternGroupIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",currentBcastPatternIndex);
}

void bcastPatternTabIndexPlus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastPatternListIndex++;
}

/*      convert      */

extern RLSTATUS bcastSipListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char  pValue[8] = {0};
    
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';
    }
	
    return configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_SIPLIST_ENABLE, pValue);
}

extern void bcastSipListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};

    configItemValueGetWithLen(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_SIPLIST_ENABLE, pValue, sizeof(pValue));
    if (atoi(pValue) == TRUE)
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize,kVD_CheckBoxChecked);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
    return;
}

void bcastSipIndexWebInit()
{
    curBcastSipIndex = 0;
}

void bcastSipNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",BCAST_SIP_NUMS_MAX);
}

void bcastSipWebNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (curBcastSipIndex+1));
}

void bcastSipWebEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char pValue[20];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    memset(pValue, 0 ,sizeof(pValue));
    index = curBcastSipIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_ENABLE);
    num = configItemValueGetInteger(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS bcastSipWebEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];
    status_t ret = 0;
    int32_t result = 0;

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_ENABLE);
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    ret = configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pValue);
    return OK;
}

void bcastSipWebNumerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    memset(itemName, 0, sizeof(itemName));

    index = curBcastSipIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_NUMBER);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastSipWebNumerWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_NUMBER);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pInputBuf);
}

void bcastSipWebDTMFRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;

    memset(itemName, 0, sizeof(itemName));

    index = curBcastSipIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_DTMF);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastSipWebDTMFWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_DTMF);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pInputBuf);
}

void bcastSipListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastSipAddrListIndex = 0;
}

void bcastAddrIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastSipAddrListIndex+1);
}

RLSTATUS bcastSipAddrWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_DEST);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pInputBuf);
}

void bcastSipAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_DEST);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, temp, kMagicMarkupBufferSize);

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, atoi(temp), CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

void bcastSipAddrNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, bcastSipAddrListIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastSipAddrListIndex+1);
    }
}

void bcastSipAddrSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    
    char itemName1[40];
    char destItemName[40];
    
    char pTempString[32] = {0};
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_DEST);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, temp);
    i = atoi(temp);
    if (bcastSipAddrListIndex + 1 == i)
    {
          uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}


void BcastSipAddrPlusRead()
{
    bcastSipAddrListIndex++;
}

void bcastSipPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastSipPatternIndex = 0;
}

void bcastModeIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastSipPatternIndex+1);
}

RLSTATUS bcastSipModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_PATTERN);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pInputBuf);
}

void bcastSipPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_PATTERN);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

void bcastSipPatternSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char patternItemName[40];
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    char itemName1[40];

    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_PATTERN);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, temp);
    i = atoi(temp);

    if (bcastSipPatternIndex + 1 == i)
    {
          uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }

}

void bcastSipPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
     char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, bcastSipPatternIndex+1, CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastSipPatternIndex+1);
    }
}

void BcastSipModePlusRead()
{
    bcastSipPatternIndex++;
}

RLSTATUS bcastSipDirectionWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_DIRECTION);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastSipDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    sbyte   pTempString[32];
    char itemValue[16];
    char itemName[40];

    memset(itemValue, 0, sizeof(itemValue));
    memset(itemName, 0, sizeof(itemName));

    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_DIRECTION);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, itemValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(itemValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

RLSTATUS bcastSipRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_PLAYTYPE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pInputBuf);

    return OK;
}

void bcastSipRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastSipRingTypeIndex = 0;
    if (NULL != gBcastRingAudioFileList)
    {
        while (FALSE == uListEol(gBcastRingAudioFileList, 0))
        {
            uListRemoveAndFree(gBcastRingAudioFileList, 0, NULL);
        }

        uListUninit(gBcastRingAudioFileList);
    }
    gBcastRingAudioFileList = bcastUpgradeRingFileListGet();
}

void bcastSipRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = uListSize(gBcastRingAudioFileList);
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d", num > 0 ? num : 0);
}

void BcastSipRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    sbyte4  receivedOption;
    sbyte   pTempString[32];

    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_PLAYTYPE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, (char *)pOutputBuf);
}

void bcastSipRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;

    fileName = uListGet(gBcastRingAudioFileList, bcastSipRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(bcastWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void bcastSipTypeTabIndexPlusRead()
{
    bcastSipRingTypeIndex++;
}

void bcastSipIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    curBcastSipIndex++;
}

void bcastAddrNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
}

extern RLSTATUS bcastSipActionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_ACTION);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, (char *)pInputBuf);
    return OK;
}

extern void bcastSipActionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};
    sbyte4 receivedOption;
    char pTempString[32];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_ACTION);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(pValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

RLSTATUS bcastSipRepeatModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_REPEATMODE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastSipRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    char itemValue[16];

    memset(itemValue, 0, sizeof(itemValue));
    memset(itemName, 0 ,sizeof(itemName));

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, curBcastSipIndex+1, CONFIG_BCAST_SIP_REPEATMODE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, itemValue);
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(itemValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

void bcastSipRepeatModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = curBcastSipIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_REMODEVALUE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastSipRepeatModeValueWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_SIP_PREFIX, index, CONFIG_BCAST_SIP_REMODEVALUE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST, itemName, (char *)pInputBuf);
    return OK;
}

/***                       command                        ***/

extern RLSTATUS bcastCommandListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char  pValue[8] = {0};
    
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';
    }
	
    return configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_COMMAND_LIST_ENABLE, pValue);
}

extern void bcastCommandListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};

    configItemValueGetWithLen(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_COMMAND_LIST_ENABLE, pValue, sizeof(pValue));
    if (atoi(pValue) == TRUE)
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize,kVD_CheckBoxChecked);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
    return;
}

void bcastCommandIndexWebInit()
{
    gBcastCommandListIndex = 0;
}

void bcastCommandNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",BCAST_COMMAND_NUMS_MAX);
}

void bcastCommandWebNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (gBcastCommandListIndex+1));
}

void bcastCommandWebEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = gBcastCommandListIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_ENABLE);
    num = configItemValueGetInteger(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS bcastCommandWebEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];
    status_t ret = 0;
    int32_t result = 0;

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_ENABLE);
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    ret = configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pValue);
    return OK;
}

void bcastCommandNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    memset(itemName, 0, sizeof(itemName));

    index = gBcastCommandListIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_NAME);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastCommandNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_NAME);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pInputBuf);
}

void bcastCommandUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;

    memset(itemName, 0, sizeof(itemName));

    index = gBcastCommandListIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_URL);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastCommandUrlWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_URL);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pInputBuf);
}

void bcastCommandDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_DEST);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, temp, kMagicMarkupBufferSize);

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, atoi(temp), CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

RLSTATUS bcastCommandDestWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_DEST);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pInputBuf);
}

void bcastCommandDestListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gbcastCommandDestIndex = 0;
}

void bcastCommandDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_DEST);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, temp);
    i = atoi(temp);
    if (gbcastCommandDestIndex + 1 == i)
    {
          uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}

void bcastCommandDestNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
}

void bcastCommandDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gbcastCommandDestIndex+1);
}

void bcastCommandDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, gbcastCommandDestIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",gbcastCommandDestIndex+1);
    }
}

void BcastCommandDestPlusRead()
{
    gbcastCommandDestIndex++;
}

void bcastCommandPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gbcastCommandPatternIndex = 0;
}

void bcastCommandPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gbcastCommandPatternIndex+1);
}

void bcastCommandPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_PATTERN);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, temp, kMagicMarkupBufferSize);

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, atoi(temp), CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

RLSTATUS bcastCommandPatternWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_PATTERN);
    return configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pInputBuf);
}

void bcastCommandPatternSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char patternItemName[40];
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    char itemName1[40];

    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_PATTERN);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, temp);
    i = atoi(temp);

    if (gbcastCommandPatternIndex + 1 == i)
    {
          uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }

}

void bcastCommandPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_PATTERN_NUMS_MAX);
}

void bcastCommandPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
     char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, gbcastCommandPatternIndex+1, CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",gbcastCommandPatternIndex+1);
    }
}

void BcastCommandPatternPlusRead()
{
    gbcastCommandPatternIndex++;
}

RLSTATUS bcastCommandDirectionWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_DIRECTION);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastCommandDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    sbyte   pTempString[32];
    char itemValue[16];
    char itemName[40];

    memset(itemValue, 0, sizeof(itemValue));
    memset(itemName, 0, sizeof(itemName));

    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_DIRECTION);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, itemValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(itemValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

void BcastCommandRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_PLAYTYPE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS bcastCommandRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_PLAYTYPE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pInputBuf);

    return OK;
}

void bcastCommandRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gbcastCommandRingTypeIndex = 0;
    if (NULL != gBcastRingAudioFileList)
    {
        while (FALSE == uListEol(gBcastRingAudioFileList, 0))
        {
            uListRemoveAndFree(gBcastRingAudioFileList, 0, NULL);
        }

        uListUninit(gBcastRingAudioFileList);
    }
    gBcastRingAudioFileList = bcastUpgradeRingFileListGet();
}

void bcastCommandRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = uListSize(gBcastRingAudioFileList);
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d", num > 0 ? num : 0);
}

void bcastCommandRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;

    fileName = uListGet(gBcastRingAudioFileList, gbcastCommandRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(bcastWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

extern RLSTATUS bcastCommandActionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_ACTION);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, (char *)pInputBuf);
    return OK;
}

extern void bcastCommandActionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};
    sbyte4 receivedOption;
    char pTempString[32];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_ACTION);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(pValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}
RLSTATUS bcastCommandRepeatModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_REPEATMODE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastCommandRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    char itemValue[16];

    memset(itemValue, 0, sizeof(itemValue));
    memset(itemName, 0 ,sizeof(itemName));

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, gBcastCommandListIndex+1, CONFIG_BCAST_COMMAND_REPEATMODE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, itemValue);
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(itemValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

void bcastCommandReModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = gBcastCommandListIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_REMODEVALUE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, pOutputBuf);
}

RLSTATUS bcastCommandReModeValueWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_COMMAND_PREFIX, index, CONFIG_BCAST_COMMAND_REMODEVALUE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_COMMAND_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void bcastCommandRingTypeTabIndexPlus()
{
    gbcastCommandRingTypeIndex++;
}

void bcastCommandIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastCommandListIndex++;
}

/***                  Time plan                        ***/
extern RLSTATUS bcastTPListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_TP_LIST_ENABLE, (char *)pInputBuf);
}

extern void bcastTPListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_TP_LIST_ENABLE, (char *)pOutputBuf);
}

extern RLSTATUS bcastTPPauseListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_TPPAUSE_LIST_ENABLE, (char *)pInputBuf);
}

extern void bcastTPPauseListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_TPPAUSE_LIST_ENABLE, (char *)pOutputBuf);
}

extern RLSTATUS deleteBcastTimePlanInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char deleteTime[400];
    char deleteId[16];
    char temp[400];
    
    char tempTime[400];
    char *pColon = NULL;
    int id;
    char *tmp =NULL;
    int32_t i = 0;
    char itemName[40];

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Delete_ID_W", deleteId, sizeof(deleteId)))
    {
        if(0 < atoi(deleteId) && atoi(deleteId) <= bcastTimePlanConfigTotalNumberGetCb())
        {
            if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Delete_Date_W", deleteTime, 400))
            {
                memset(itemName, 0, sizeof(itemName));
                sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, atoi(deleteId), CONFIG_BCAST_TIMEPLAN_PAUSEDATE);
                configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, temp);
                if(0 != strlen(temp))
                {
                    snprintf(tempTime, sizeof(tempTime),"%s;%s", temp, deleteTime);
                    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, tempTime);
                }
                else
                {
                    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, deleteTime);
                }
                configApplySave();
            }
        }
    }
    return OK;
}

extern RLSTATUS deleteBcastTimePlanListInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char selectSets[400];
    char *pColon = NULL;
    int id;
    char *tmp =NULL;
    int32_t i = 0;

    if(OK == CgiLookup(pEnv, "Bcast_TimePlanList_Delete_ID_W", selectSets, 400))
    {
        if(strlen(selectSets) == 0)
        {
             return ERROR;
        }

        pColon = strtok_r(selectSets, ";", &tmp);
        while(pColon)
        {
            id = atoi(pColon);
            id -= i;
            configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, id);
            i++;
            pColon = strtok_r(NULL, ";", &tmp);
        }
        configApplySave();
        return OK;
    }
    else 
    {
        return ERROR;
    }
    return OK;
}

extern RLSTATUS deleteAllBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configGroupClear(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST);
    configApply();
    return OK;
}

extern void bcastTPCurrentDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    time_t cTime = 0;
    struct tm *localTime = NULL;
    cTime = time(NULL);
    localTime = localtime(&cTime);
    char date[40];
    if (NULL == localTime)
    {
        logWarn(bcastWebLogName, "%s localtime get fail \n", __FUNCTION__);
        return ERROR;
    }
    snprintf(date,sizeof(date),"%d.%d",localTime->tm_year + 1900,localTime->tm_mon +1);
    sprintf(pOutputBuf,"%s",date);
}

extern void bcastTPPauseDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char deleteTime[400];
    char deleteId[16];
    char *pColon = NULL;
    int id;
    char *tmp =NULL;
    int32_t i = 0;
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, gBcastTimePlanListIndex, CONFIG_BCAST_TIMEPLAN_PAUSEDATE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, (char *)pOutputBuf);
}

extern RLSTATUS writeAddBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char enable[8] = {0};
    char name[128] = {0};
    char color[64] = {0};
    char direction[8] = {0};
    char pattern[8] = {0};
    char repeatMode[8] = {0};
    char repeatModeValue[20] = {0};
    char dest[8] = {0};
    char ringType[128] = {0};
    char repeat[8] = {0};
    char startTime[16] = {0};
    char endTime[16] = {0};
    char data[96] = {0}; 
    char itemName[40];
    int32_t timePlanIndex = 0;
    int32_t addResult = 0;

    
    if(OK != CgiLookup(pEnv, "Bcast_TimePlan_Enable_W", enable, sizeof(enable)))
    {
        return ERROR;
    } 

    timePlanIndex = configGroupAdd(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST);
    if (timePlanIndex == ERROR)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60101, NULL);
        return ERROR;
    }
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_ENABLE);
    configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, enable);
    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Name_W", name, sizeof(name)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_NAME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, name);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Category_W", color, sizeof(color)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_COLOR);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, color);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TP_Direction_W", direction, sizeof(direction)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_DIRECTION);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, direction);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Pattern_W", pattern, sizeof(pattern)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_PATTERN);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, pattern);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TP_RepeatMode_W", repeatMode, sizeof(repeatMode)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEATMODE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeatMode);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TP_ReModeValue_W", repeatModeValue, sizeof(repeatModeValue)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REMODEVAL);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeatModeValue);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Dest_W", dest, sizeof(dest)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_DEST);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, dest);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TP_RingType_W", ringType, sizeof(ringType)))
    {
        if(0 != strlen(ringType))
        {
            memset(itemName, 0, sizeof(itemName));
            sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_RING);
            configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, ringType);
        }
    }

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Repeat_W", repeat, sizeof(repeat)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEAT);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeat);
    }

    if (TIME_PLAN_REPAT_MONTHLY >= atoi(repeat))
    {
        CgiLookup(pEnv, "Bcast_TimePlan_StartTime_W", startTime, sizeof(startTime));
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_STARTTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, startTime);
		
        CgiLookup(pEnv, "Bcast_TimePlan_EndTime_W", endTime, sizeof(endTime));
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_ENDTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, endTime);
		
        if (TIME_PLAN_REPAT_WEEKLY == atoi(repeat) || TIME_PLAN_REPAT_MONTHLY==atoi(repeat) || TIME_PLAN_REPAT_NONE==atoi(repeat))
        {
            CgiLookup(pEnv, "Bcast_TimePlan_RepeatDate_W", data, sizeof(data));
        }
        else
        {
            memset(data, 0, sizeof(data));
        }
		
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEATDATE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, data);
    } 
    if (OK != configApplySave())
    {
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, timePlanIndex);
        addResult = configErrNoGet();
        if(CONF_ETIMEPLAN_UP_TO_MAX == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60101, NULL);
            return ERROR;
        }
        else if (CONF_ETIMEPLAN_ALREADY_EXIST == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60100, NULL);
            return ERROR;
        }
        else if (CONF_ETIMEPLAN_DATE_DEFECT == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9253, NULL);
            return ERROR;
        }
        else
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9199, NULL);
            return ERROR;
        }
    }
    return OK;
}

extern RLSTATUS modifyBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char enable[8] = {0};
    char name[128] = {0};
    char color[64] = {0};
    char direction[8] = {0};
    char pattern[8] = {0};
    char repeatMode[8] = {0};
    char repeatModeValue[20] = {0};
    char dest[8] = {0};
    char ringType[128] = {0};
    char repeat[8] = {0};
    char startTime[16] = {0};
    char endTime[16] = {0};
    char data[96] = {0}; 
    char itemName[40];
    int32_t timePlanIndex = 0;
    int32_t addResult = 0;
    
    int32_t Result = 0;
    
    if(OK != CgiLookup(pEnv, "Bcast_TimePlan_Enable_W", enable, sizeof(enable)))
    {
        return ERROR;
    } 
    timePlanIndex = atoi(pInputBuf);
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_ENABLE);
    Result = configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, enable);
    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Name_W", name, sizeof(name)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_NAME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, name);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Category_W", color, sizeof(color)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_COLOR);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, color);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TP_Direction_W", direction, sizeof(direction)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_DIRECTION);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, direction);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Pattern_W", pattern, sizeof(pattern)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_PATTERN);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, pattern);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TP_RepeatMode_W", repeatMode, sizeof(repeatMode)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEATMODE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeatMode);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TP_ReModeValue_W", repeatModeValue, sizeof(repeatModeValue)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REMODEVAL);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeatModeValue);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Dest_W", dest, sizeof(dest)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_DEST);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, dest);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TP_RingType_W", ringType, sizeof(ringType)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_RING);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, ringType);
    }

    if(OK == CgiLookup(pEnv, "Bcast_TimePlan_Repeat_W", repeat, sizeof(repeat)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEAT);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, repeat);
    }

    if (TIME_PLAN_REPAT_MONTHLY >= atoi(repeat))
    {
        CgiLookup(pEnv, "Bcast_TimePlan_StartTime_W", startTime, sizeof(startTime));
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_STARTTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, startTime);
		
        CgiLookup(pEnv, "Bcast_TimePlan_EndTime_W", endTime, sizeof(endTime));
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_ENDTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, endTime);
		
        if (TIME_PLAN_REPAT_WEEKLY == atoi(repeat) || TIME_PLAN_REPAT_MONTHLY==atoi(repeat) || TIME_PLAN_REPAT_NONE==atoi(repeat))
        {
            CgiLookup(pEnv, "Bcast_TimePlan_RepeatDate_W", data, sizeof(data));
        }
        else
        {
            memset(data, 0, sizeof(data));
        }
		
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, timePlanIndex, CONFIG_BCAST_TIMEPLAN_REPEATDATE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, data);
    } 

    if (OK != configApplySave())
    {
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, timePlanIndex);
        addResult = configErrNoGet();
        if(CONF_ETIMEPLAN_UP_TO_MAX == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60101, NULL);
            return ERROR;
        }
        else if (CONF_ETIMEPLAN_ALREADY_EXIST == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60100, NULL);
            return ERROR;
        }
        else if (CONF_ETIMEPLAN_DATE_DEFECT == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9253, NULL);
            return ERROR;
        }
        else
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9199, NULL);
            return ERROR;
        }
    }
    return OK;
}

void bcastTPListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastTimePlanListIndex = 1;
}

void bcastTPNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", bcastTimePlanConfigTotalNumberGetCb());
}

void bcastTPIDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    timePlanConfig = bcastConfTimeplanInfoGetByIndex(gBcastTimePlanListIndex);
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", gBcastTimePlanListIndex);
    }
}

extern void bcastTPEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->enable);
    }
}

void bcastTPNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanConfig->timaPlanName);
    }
}

extern void bcastTPCategoryRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanConfig->color);
    }
}

extern void bcastTPDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->direction);
        }

}

void bcastTPRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastTPRingTypeIndex = 0;
    if (NULL != gBcastRingAudioFileList)
    {
        while (FALSE == uListEol(gBcastRingAudioFileList, 0))
        {
            uListRemoveAndFree(gBcastRingAudioFileList, 0, NULL);
        }

        uListUninit(gBcastRingAudioFileList);
    }
    gBcastRingAudioFileList = bcastUpgradeRingFileListGet();
}

void bcastTPRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = uListSize(gBcastRingAudioFileList);
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d", num > 0 ? num : 0);
}

void bcastTPRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;

    fileName = uListGet(gBcastRingAudioFileList, bcastTPRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(bcastWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void bcastTPRingTypeIndexPlusRead()
{
    bcastTPRingTypeIndex++;
}

void BcastTPRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, gBcastTimePlanListIndex, CONFIG_BCAST_TIMEPLAN_RING);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastTPDestListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastTPDestListIndex = 0;
}

void bcastTPDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
}

void bcastTPDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastTPDestListIndex+1);
}

void bcastTPDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, bcastTPDestListIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastTPDestListIndex+1);
    }
}
void BcastTPDestPlusRead()
{
    bcastTPDestListIndex++;
}

void bcastTPDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->destIndex);
    }
}

void bcastTPPatternListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastTPPatternListIndex = 0;
}

void bcastTPPatternNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_PATTERN_NUMS_MAX);
}

void bcastTPPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastTPPatternListIndex+1);
}

void bcastTPPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, bcastTPPatternListIndex+1, CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastTPPatternListIndex+1);
    }
}

void BcastTPPatternPlusRead()
{
    bcastTPPatternListIndex++;
}

void bcastTPPatternSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->patternIndex);
    }
}

extern void bcastTPRepeatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
         snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->repeatType);
    }
}

extern void bcastTPRepeatDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
         snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanConfig->repeatDate);
    }
}

extern void bcastTPStartTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{

    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanConfig->startTime);
    }
}

extern void bcastTPEndTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanConfig->endTime);
    }
}

void bcastTPRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->ringMode);
    }
}

void bcastTPRepeatModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", timePlanConfig->ringModeValue);
    }
}


void bcastTPIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastTimePlanListIndex++;
}

/***       time plan pause       ***/

extern RLSTATUS writeAddBcastTimePlanPause(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t timePlanPauseIndex = 0;
    char name[128] = {0};
    char itemName[40];
    char startTime[16] = {0};
    char stopTime[16] = {0};
    int32_t addResult = 0;
    char *pColon = NULL;
    int i = 0;
    int j = 0;
    char *tmp =NULL;
    char startTimeTempYear[16] = {0};
    char startTimeTempMon[16] = {0};
    char startTimeTempDay[16] = {0};
    char startTimeTemp[16] = {0};
    char stopTimeTempYear[16] = {0};
    char stopTimeTempMon[16] = {0};
    char stopTimeTempDay[16] = {0};
    char stopTimeTemp[16] = {0};
    int32_t ret = -1;
    timePlanPauseIndex = configGroupAdd(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST);
    if (timePlanPauseIndex == ERROR)
    {
        return ERROR;
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlanPause_Name_W", name, sizeof(name)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PAUSE_PREFIX, timePlanPauseIndex, CONFIG_BCAST_TIMEPLAN_PAUSE_NAME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, itemName, name);
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlanPause_StartTime_W", startTime, sizeof(startTime)))
    {
        if(0 != strlen(startTime))
        {
            pColon = strtok_r(startTime, "-", &tmp);
            snprintf(startTimeTempYear,sizeof(startTimeTempYear),"%s",pColon);
            for(i;i<2;i++)
            {
                pColon = strtok_r(NULL, "-", &tmp);
                if(i == 0)
                {
                    snprintf(startTimeTempMon,sizeof(startTimeTempMon),"%s",pColon);
                }
                else
                {
                    snprintf(startTimeTempDay,sizeof(startTimeTempDay),"%s",pColon);
                }
            }
            snprintf(startTimeTemp,sizeof(startTimeTemp),"%s/%s/%s",startTimeTempYear,startTimeTempMon,startTimeTempDay);
        }
        else
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9199, NULL);
            configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, timePlanPauseIndex);
            return ERROR;
        }
    }
    if(OK == CgiLookup(pEnv, "Bcast_TimePlanPause_EndTime_W", stopTime, sizeof(stopTime)))
    {
        if(0 != strlen(stopTime))
        {
            pColon = strtok_r(stopTime, "-", &tmp);
            snprintf(stopTimeTempYear,sizeof(stopTimeTempYear),"%s",pColon);
            for(j;j<2;j++)
            {
                pColon = strtok_r(NULL, "-", &tmp);
                if(j == 0)
                {
                    snprintf(stopTimeTempMon,sizeof(stopTimeTempMon),"%s",pColon);
                }
                else
                {
                    snprintf(stopTimeTempDay,sizeof(stopTimeTempDay),"%s",pColon);
                }
            }
            snprintf(stopTimeTemp,sizeof(stopTimeTemp),"%s/%s/%s",stopTimeTempYear,stopTimeTempMon,stopTimeTempDay);
        }
        else
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9199, NULL);
            configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, timePlanPauseIndex);
            return ERROR;
        }
    }
    if(atoi(startTimeTempYear) < atoi(stopTimeTempYear))
    {
        ret = 1;
    }
    else if(atoi(startTimeTempYear) == atoi(stopTimeTempYear))
    {
        if(atoi(startTimeTempMon) < atoi(stopTimeTempMon))
        {
            ret = 1;
        }
        else if(atoi(startTimeTempMon) == atoi(stopTimeTempMon))
        {
            if(atoi(startTimeTempDay) < atoi(stopTimeTempDay))
            {
                ret = 1;
            }
            else if(atoi(startTimeTempDay) == atoi(stopTimeTempDay))
            {
                ret = 0;
            }
            else
            {
                ret = -1;
            }
        }
        else
        {
            ret = -1;
        }
    }
    else
    {
        ret = -1;
    }
    if(ret == 1)
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PAUSE_PREFIX, timePlanPauseIndex, CONFIG_BCAST_TIMEPLAN_PAUSE_STARTTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, itemName, startTimeTemp);

        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PAUSE_PREFIX, timePlanPauseIndex, CONFIG_BCAST_TIMEPLAN_PAUSE_ENDTIME);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, itemName, stopTimeTemp);
    }
    else
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -9199, NULL);
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, timePlanPauseIndex);
        return ERROR;
    }
    if (OK != configApplySave())
    {
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, timePlanPauseIndex);
        addResult = configErrNoGet();
        if(CONF_OK != addResult)
        {
            return ERROR;
        }
    }
    return OK;
}

extern RLSTATUS deleteBcastTimePlanPauseListInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char selectSets[400];
    char *pColon = NULL;
    int id;
    char *tmp =NULL;
    int32_t i = 0;
    if(OK == CgiLookup(pEnv, "Bcast_TimePlanPause_Delete_ID_W", selectSets, 400))
    {
        if(strlen(selectSets) == 0)
        {
             return ERROR;
        }

        pColon = strtok_r(selectSets, ";", &tmp);
        while(pColon)
        {
            id = atoi(pColon);
            id -= i;
            configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_PAUSE_LIST, id);
            i++;
            pColon = strtok_r(NULL, ";", &tmp);
        }
        configApplySave();
        return OK;
    }
    else 
    {
        return ERROR;
    }
    return OK;
}

void bcastTPPauseListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastTimePlanPauseListIndex = 1;
}

void bcastTPPauseNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", bcastTimePlanPauseTotalNumberGet());
}

void bcastTPPauseIDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    timePlanPauseConfig = bcastConfTimeplanPauseInfoGetByIndex(gBcastTimePlanPauseListIndex);
    if (timePlanPauseConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", gBcastTimePlanPauseListIndex);
    }
}

void bcastTPPauseNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanPauseConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanPauseConfig->name);
    }
}

extern void bcastTPPauseStartTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{

    if (timePlanPauseConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanPauseConfig->startTime);
    }
}

extern void bcastTPPauseStopTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (timePlanPauseConfig)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", timePlanPauseConfig->stopTime);
    }
}

void bcastTPPauseIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gBcastTimePlanPauseListIndex++;
}

/***                  line in                        ***/
extern RLSTATUS bcastLineInListModeWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_MODE, (char *)pInputBuf);
}

extern void bcastLineInListModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};
    sbyte4 receivedOption;
    char pTempString[32];

    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_MODE, pValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(pValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

extern RLSTATUS bcastLineInListDirectionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_DIRECTION, (char *)pInputBuf);
}

extern void bcastLineInListDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20] = {0};
    sbyte4 receivedOption;
    char pTempString[32];

    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_DIRECTION, pValue);

    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (receivedOption == atoi(pValue))
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
}

RLSTATUS bcastLineInDestWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_DEST, (char *)pInputBuf);
}

void bcastLineInDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_DEST, temp, sizeof(temp));

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, atoi(temp), CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

void bcastLineInDestInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastLineInDestListIndex = 0;
}

void bcastLineInDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pTempString[32] = {0};
    char temp[FILE_NAME_LEN_MAX];
    int i = 0;
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_DEST, temp);
    i = atoi(temp);
    if (bcastLineInDestListIndex + 1 == i)
    {
          uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}

void bcastLineInDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
}

void bcastLineInDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastLineInDestListIndex+1);
}

void bcastLineInDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char temp[FILE_NAME_LEN_MAX];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, bcastLineInDestListIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastLineInDestListIndex+1);
    }
}

void BcastLineInDestPlusRead()
{
    bcastLineInDestListIndex++;
}

RLSTATUS bcastLineInRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_PLAYTYPE, (char *)pInputBuf);
}

void BcastLineInRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    configItemValueGet(CONFIG_BCAST_MODULE, "", CONFIG_BCAST_LINEIN_PLAYTYPE, (char *)pOutputBuf);
}

void bcastLineInRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastLineInRingTypeIndex = 0;
    if (NULL != gBcastRingAudioFileList)
    {
        while (FALSE == uListEol(gBcastRingAudioFileList, 0))
        {
            uListRemoveAndFree(gBcastRingAudioFileList, 0, NULL);
        }

        uListUninit(gBcastRingAudioFileList);
    }
    gBcastRingAudioFileList = bcastUpgradeRingFileListGet();
}

void bcastLineInRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = uListSize(gBcastRingAudioFileList);
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d", num > 0 ? num : 0);
}

void bcastLineInRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;

    fileName = uListGet(gBcastRingAudioFileList, bcastLineInRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(bcastWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void bcastLineInRingTypeTabIndexPlusRead()
{
    bcastLineInRingTypeIndex++;
}

/***       bcast key       ***/

extern RLSTATUS writeAddBcastKey(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t addResult = 0;
    int32_t bacstKeyIndex = 0;
    char key[32] = {0};
    char triggerMode[8] = {0};
    char repeatMode[8] = {0};
    char repeatModeValue[20] = {0};
    char direction[8] = {0};
    char dest[8] = {0};
    char pattern[8] = {0};
    char ringType[128] = {0};

    bacstKeyIndex = configGroupAdd(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST);
    if (bacstKeyIndex == ERROR)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60101, NULL);
        return ERROR;
    }
    if(OK == CgiLookup(pEnv, "BcastKey_Key", key, sizeof(key)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_SELECT);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, key);
    }
    if(OK == CgiLookup(pEnv, "BcastKey_TriggerMode", triggerMode, sizeof(triggerMode)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_TRIGGERMODE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, triggerMode);
    }
    if(OK == CgiLookup(pEnv, "BcastKey_RepeatMode", repeatMode, sizeof(repeatMode)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_PLAYMODE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, repeatMode);
    }
    if(OK == CgiLookup(pEnv, "BcastKey_RepeatValue", repeatModeValue, sizeof(repeatModeValue)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_REMODEVALUE);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, repeatModeValue);
    }
    if(OK == CgiLookup(pEnv, "BcastKey_Direction", direction, sizeof(direction)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_DIRECTION);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, direction);
    }
    if(OK == CgiLookup(pEnv, "BcastKey_McastDest", dest, sizeof(dest)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_DEST);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, dest);
    }

    if(OK == CgiLookup(pEnv, "Bcast_Key_Pattern", pattern, sizeof(pattern)))
    {
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_PATTERN);
        configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, pattern);
    }

    if(OK == CgiLookup(pEnv, "Bcast_Key_RingType", ringType, sizeof(ringType)))
    {
        if(0 != strlen(ringType))
        {
            memset(itemName, 0, sizeof(itemName));
            sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, bacstKeyIndex, CONFIG_BCAST_KEY_PROMPTTONE);
            configItemValueSet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, ringType);
        }
    }
    if (OK != configApplySave())
    {
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, bacstKeyIndex);
        addResult = configErrNoGet();
        if(CONF_EVAL_INVALID == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60103, NULL);
            return ERROR;
        }
        else if(CONF_ETIMEPLAN_UP_TO_MAX == addResult)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60104, NULL);
            return ERROR;
        }
        else
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -9199, NULL);
            return ERROR;
        }
    }
    return OK;
}

void bcastKeyDestInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastKeyDestListIndex = 0;
}

void bcastKeyDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_DEST_NUMS_MAX);
}

void bcastKeyDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastKeyDestListIndex+1);
}

void bcastKeyDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char temp[FILE_NAME_LEN_MAX];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, bcastKeyDestListIndex+1, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastKeyDestListIndex+1);
    }
}

void bcastKeyDestPlusRead()
{
    bcastKeyDestListIndex++;
}
void bcastKeyPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastKeyPatternIndex = 0;
}

void bcastKeyPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", BCAST_PATTERN_NUMS_MAX);
}

void bcastKeyPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",bcastKeyPatternIndex+1);
}

void bcastKeyPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, bcastKeyPatternIndex+1, CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName, temp, kMagicMarkupBufferSize);
    if(0 != strlen(temp))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",bcastKeyPatternIndex+1);
    }
}

void bcastKeyPatternPlusRead()
{
    bcastKeyPatternIndex++;
}

void bcastKeyRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    bcastKeyRingTypeIndex = 0;
    if (NULL != gBcastRingAudioFileList)
    {
        while (FALSE == uListEol(gBcastRingAudioFileList, 0))
        {
            uListRemoveAndFree(gBcastRingAudioFileList, 0, NULL);
        }

        uListUninit(gBcastRingAudioFileList);
    }
    gBcastRingAudioFileList = bcastUpgradeRingFileListGet();
}

void bcastKeyRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = uListSize(gBcastRingAudioFileList);
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d", num > 0 ? num : 0);
}

void bcastKeyRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;

    fileName = uListGet(gBcastRingAudioFileList, bcastKeyRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(bcastWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void bcastKeyRingTypeTabIndexPlusRead()
{
    bcastKeyRingTypeIndex++;
}

void bcastKeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs)
{
    currentIndex = 0;
}

void getCurrentBcastKeyTabindex(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", currentIndex+1);
}

void bcastKeyNumEntryIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d", configGroupTotalNumberGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST));
}

void bcastKeyNumTabIndexPlus()
{
    currentIndex++;
}

void bcastKeyKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex + 1, CONFIG_BCAST_KEY_SELECT);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastKeyTriggerModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex + 1, CONFIG_BCAST_KEY_TRIGGERMODE);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastKeyPlayModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex + 1, CONFIG_BCAST_KEY_PLAYMODE);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastKeyRepeatValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex + 1, CONFIG_BCAST_KEY_REMODEVALUE);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastKeyDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4  receivedOption;
    sbyte   pTempString[32];
    char itemValue[16];
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));

    sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex+1, CONFIG_BCAST_KEY_DIRECTION);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf, kMagicMarkupBufferSize);
}

void bcastKeyDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    char temp1[FILE_NAME_LEN_MAX];
    char itemName1[40];
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex+1, CONFIG_BCAST_KEY_DEST);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, temp);
    i = atoi(temp);

    memset(temp1, 0, sizeof(temp1));
    memset(itemName1, 0, sizeof(itemName1));
    sprintf(itemName1, "%s%d %s", CONFIG_BCAST_DEST_PREFIX, i, CONFIG_BCAST_DEST_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST, itemName1, temp1, kMagicMarkupBufferSize);
    if(0 != strlen(temp1))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp1);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",i);
    }
}

void bcastKeyPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    char tempName[FILE_NAME_LEN_MAX];
    int i = 0;
    char itemName1[40];
    char temp1[FILE_NAME_LEN_MAX];
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex+1, CONFIG_BCAST_KEY_PATTERN);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, temp);
    i = atoi(temp);

    memset(temp1, 0, sizeof(temp1));
    memset(itemName1, 0, sizeof(itemName1));
    sprintf(itemName1, "%s%d %s", CONFIG_BCAST_RULE_PREFIX, i, CONFIG_BCAST_RULE_NAME);
    configItemValueGetWithLen(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST, itemName1, temp1, kMagicMarkupBufferSize);
    if(0 != strlen(temp1))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, temp1);
    }
    else
    {
        snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%d",i);
    }
}

void bcastKeyRingTypeRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char itemName[40];

    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_BCAST_KEY_PREFIX, currentIndex+1, CONFIG_BCAST_KEY_PROMPTTONE);
    configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, itemName, (char *)pOutputBuf);
}

extern RLSTATUS bcastKeyTabDelete(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pIndexEntry[20] = {0};

    memset(pIndexEntry, 0, sizeof(pIndexEntry));
    if (OK == CgiLookup(pEnv, "Bcast_Key_NumTabIndex_R", pIndexEntry, sizeof(pIndexEntry)))
    {
        if(0 == strlen(pIndexEntry)) 
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -1408, NULL);
            return ERROR;
        }
        configGroupDelete(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST, atoi(pIndexEntry));
        configApplySave();
    }
    else
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -1408, NULL);
        return ERROR;
    }

    return OK;
}

status_t bcastWebModuleInit()
{   
    printf("->  %s ========================================\n", __FUNCTION__);
    DB_CreateEntry("BCAST_LINEIN_SUPPORT_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastLineInSupportRead, NULL, NULL, 0);
    /* destination */
    DB_CreateEntry("BcastDest_TabInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastDestTblInit, NULL, NULL, 0);
    DB_CreateEntry("BcastDest_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastDestNumRead, NULL, NULL, 0);
    DB_CreateEntry("BcastDest_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastDestReadIndexShow, NULL, NULL, 0);
    DB_CreateEntry("BcastDest_Name_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastDestReadNameShow, bcastDestWriteNameShow, NULL, 0);
    DB_CreateEntry("BcastDest_Addr_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastDestReadAddrShow, bcastDestWriteAddrShow, NULL, 0);
    DB_CreateEntry("BcastDest_Port_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastDestReadPortShow, bcastDestWritePortShow, NULL, 0);
    DB_CreateEntry("BcastDest_TabIndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastDestReadTabIndexPlus, NULL, NULL, 0);
    DB_CreateEntry("BcastDest_Codec_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastDestWriteCodecShow, NULL, 0);
    DB_CreateEntry("BcastDest_Codec_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastDestCodecNumIndexRead, NULL, NULL, 0);

    /* pattern */
    DB_CreateEntry("Bcast_Pattern_TabInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastPatternTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Pattern_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastPatternNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_PatternGroup_Index_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastPatternIndexWrite, NULL, 0);
    DB_CreateEntry("Bcast_PatternGroup_Index_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastPatternGroupIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Pattern_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastPatternReadIndexShow, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Pattern_Name_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastPatternNameRead, bcastPatternNameWrite, NULL, 0);
    DB_CreateEntry("Bcast_Pattern_TabIndexPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastPatternTabIndexPlus, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Pattern_RingType_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastPatternRingSelectRead, bcastPatternRingSelectWrite, NULL, 0);

    /* Sip convert */
    DB_CreateEntry("Bcast_SipList_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipListEnableRead, bcastSipListEnableWrite, NULL, 0);
    DB_CreateEntry("BcastSip_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL,bcastSipIndexWebInit, NULL, NULL, 0);
    DB_CreateEntry("BcastSip_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipWebNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipWebEnableRead, bcastSipWebEnableWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Numer_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipWebNumerRead, bcastSipWebNumerWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_DTMF_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipWebDTMFRead, bcastSipWebDTMFWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Dest_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastSipAddrRead, bcastSipAddrWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_DestInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_SipDestSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipAddrSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_DestNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastAddrNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Dest_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastAddrIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastSipAddrNameGet, NULL, NULL, 0);
    DB_CreateEntry("BcastSip_DestPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastSipAddrPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Pattern_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastSipPatternRead, bcastSipModeWrite, NULL, 0);
    DB_CreateEntry("Bcast_SipPatternSelect_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastSipPatternSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_PatternInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipPatternInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_PatternNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastPatternNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Pattern_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastModeIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Pattern_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastSipPatternNameGet, NULL, NULL, 0);
    DB_CreateEntry("BcastSip_PatternPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastSipModePlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Direction_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastSipDirectionWrite, NULL, 0);
    DB_CreateEntry("Bcast_SipDirectionSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipDirectionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_RingType_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, BcastSipRingTypeSelectRead, bcastSipRingSelectWrite, NULL, 0);
    DB_CreateEntry("Bcast_SipRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_RingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_SipRingType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastSipRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_SipRingIndexPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipTypeTabIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_SipIndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Action_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastSipActionWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_Action_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipActionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_RepeatMode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastSipRepeatModeWrite, NULL, 0);
    DB_CreateEntry("Bcast_Sip_RepeatMode_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastSipRepeatModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Sip_RepeatModeValue_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastSipRepeatModeValueRead, bcastSipRepeatModeValueWrite, NULL, 0);
    
    /*time plan*/
    DB_CreateEntry("BcastTimePlanAdd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, writeAddBcastTimePlan, NULL, 0);
    DB_CreateEntry("BcastTimePlanDelete", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, deleteBcastTimePlanInfo, NULL, 0);
    DB_CreateEntry("BcastTimePlanDeleteAll", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, deleteBcastTimePlanListInfo, NULL, 0);
    DB_CreateEntry("DeleteAllTimedBcast", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, deleteAllBcastTimePlan, NULL, 0);
    DB_CreateEntry("BcastTimePlanModify", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, modifyBcastTimePlan, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_List_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastTPListEnableRead, bcastTPListEnableWrite, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPause_List_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastTPPauseListEnableRead, bcastTPPauseListEnableWrite, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_ID_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPIDRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanList_Init", NULL, kDTinteger, kReadAccess, 0, 0, NULL,bcastTPListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanList_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPNumsRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Enable_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPEnableRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Name_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPNameRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Category_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPCategoryRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_Direction_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPDirectionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_RingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_RingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_RingType_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_RingIndexPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastTPRingTypeIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_RingType_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastTPRingTypeSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_DestInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPDestListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_DestNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPDestNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_Dest_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPDestIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPDestNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_DestPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastTPDestPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPDestSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_PatternInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPatternListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_PatternNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPatternNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_Pattern_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPatternIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_Pattern_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPPatternNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_PatternPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastTPPatternPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Pattern_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPatternSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_Repeat_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPRepeatRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_RepeatDate_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPRepeatDateRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_StartTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPStartTimeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_EndTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPEndTimeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanIndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_CurrentDate_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPCurrentDateRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_PauseDate_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPPauseDateRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlan_RepeatMode_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPRepeatModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TP_ReModeValue_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastTPRepeatModeValueRead, NULL, NULL, 0);

    DB_CreateEntry("BcastTimePlanPauseAdd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, writeAddBcastTimePlanPause, NULL, 0);
    DB_CreateEntry("BcastTimePlanPauseDelete", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, deleteBcastTimePlanPauseListInfo, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPauseList_Init", NULL, kDTinteger, kReadAccess, 0, 0, NULL,bcastTPPauseListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPauseList_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPauseNumsRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPause_ID_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPauseIDRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPause_Name_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPPauseNameRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPause_StartTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPPauseStartTimeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPause_EndTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastTPPauseStopTimeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_TimePlanPauseIndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastTPPauseIndexPlusRead, NULL, NULL, 0);

    /* line in */
    DB_CreateEntry("Bcast_Linein_Mode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastLineInListModeWrite, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Mode_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInListModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Direction_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastLineInListDirectionWrite, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Direction_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInListDirectionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Dest_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastLineInDestRead, bcastLineInDestWrite, NULL, 0);
    DB_CreateEntry("Bcast_Linein_DestInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInDestInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_DestSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInDestSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_DestNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInDestNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Dest_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInDestIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastLineInDestNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_DestPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastLineInDestPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_RingType_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, BcastLineInRingTypeSelectRead, bcastLineInRingSelectWrite, NULL, 0);
    DB_CreateEntry("Bcast_LineinRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_RingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastLineInRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_RingType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastLineInRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Linein_RingIndexPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastLineInRingTypeTabIndexPlusRead, NULL, NULL, 0);

    /* command */
    DB_CreateEntry("Bcast_CommandList_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastCommandListEnableRead, bcastCommandListEnableWrite, NULL, 0);
    DB_CreateEntry("BcastCommand_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL,bcastCommandIndexWebInit, NULL, NULL, 0);
    DB_CreateEntry("BcastCommand_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandWebNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastCommandWebEnableRead, bcastCommandWebEnableWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_Name_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastCommandNameRead, bcastCommandNameWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_Url_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastCommandUrlRead, bcastCommandUrlWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_Dest_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastCommandDestRead, bcastCommandDestWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_destInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandDestListInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_CommandDestSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandDestSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_DestNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandDestNumsRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Dest_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandDestIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastCommandDestNameGet, NULL, NULL, 0);
    DB_CreateEntry("BcastCommand_DestPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastCommandDestPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Pattern_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, bcastCommandPatternRead, bcastCommandPatternWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_PatternInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandPatternInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_CommandPatternSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandPatternSelectRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Pattern_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandPatternIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_PatternNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandPatternNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Pattern_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastCommandPatternNameGet, NULL, NULL, 0);
    DB_CreateEntry("BcastCommand_PatternPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, BcastCommandPatternPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Direction_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastCommandDirectionWrite, NULL, 0);
    DB_CreateEntry("Bcast_CommandDirectionSelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandDirectionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_RingType_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, BcastCommandRingTypeSelectRead, bcastCommandRingSelectWrite, NULL, 0);
    DB_CreateEntry("Bcast_CommandRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_RingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_CommandRingType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastCommandRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_CommandRingIndexPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastCommandRingTypeTabIndexPlus, NULL, NULL, 0);
    DB_CreateEntry("Bcast_CommandIndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_Action_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastCommandActionWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_Action_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandActionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_RepeatMode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, bcastCommandRepeatModeWrite, NULL, 0);
    DB_CreateEntry("Bcast_Command_RepeatMode_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastCommandRepeatModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Command_ReModeValue_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastCommandReModeValueRead, bcastCommandReModeValueWrite, NULL, 0);

    /* Key */
    DB_CreateEntry("BcastKeyAdd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, writeAddBcastKey, NULL, 0);
    DB_CreateEntry("Bcast_Key_DestInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyDestInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_DestNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyDestNumsWebRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Dest_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyDestIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Dest_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastKeyDestNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_DestPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyDestPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PatternInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyPatternInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PatternNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyPatternNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Pattern_Index", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyPatternIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Pattern_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastKeyPatternNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PatternPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyPatternPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_RingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_RingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_RingType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastKeyRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_RingIndexPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyRingTypeTabIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_NumTabIndex_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, getCurrentBcastKeyTabindex, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_NumTabInit", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyTabInit, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_NumTabLen_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyNumEntryIndexRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_NumTabIndexPlusPlus", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastKeyNumTabIndexPlus, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Key_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, bcastKeyKeyRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_TriggerMode_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyTriggerModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PlayMode_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyPlayModeRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_RepeatValue_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyRepeatValueRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_Direction_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyDirectionRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_McastSDest_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyDestRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PlayList_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, bcastKeyPatternRead, NULL, NULL, 0);
    DB_CreateEntry("Bcast_Key_PromptTone_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, bcastKeyRingTypeRead, NULL, NULL, 0);
    DB_CreateEntry("BcastKeyAddDelete", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, bcastKeyTabDelete, NULL, 0);

    return OK;
}

