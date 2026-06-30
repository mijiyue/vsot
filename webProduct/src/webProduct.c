#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netinet/tcp.h>

#include <stdarg.h>
#include <linux/kernel.h> 
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <time.h>
#include <dirent.h>
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "uMem.h"
#include "ulist.h"
#include "logApi.h"
#include "osa.h"
#include "mtHttp.h"
#include "storageApi.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "vSotConfigItem.h"
#include "tamperApi.h"
#include "propApi.h"
#include "osaSocket.h"
#include "uString.h"
#include "cJSON.h"
#include "egsDbApi.h"
#include "relayLogs.h"
#include "osaSystem.h"
//#include "webApi.h"
#include "uParaJson.h"
#include "uParaUrl.h"
#include "webProduct.h"
#include "cfmApi.h"
#include "imApi.h"
#include "imCallApi.h"
#include "keywordConfig.h"
#include "keywordLogsDbApi.h"

static void webEgsFacePictureDataAddToJson(cJSON *array, char *picturePath, char *picture);

#define HTTP_GET_JSON_DATA_NAME "/api/product/jsonData"

#define VUE_ERROR_BASE  80000

#define WEB_EGS_FACE_PICTURE_LENGTH_MAX   (1024*256)

#define WEB_PRODUCT_BUFFER_LEN_128_BYTES  128

#define USE_EGS_SUMMARY_DATABASE

static takePhotoFunc_t g_web_take_photo_cb;

void webProductTakePhotoCbRegister(takePhotoFunc_t * funcs)
{
    g_web_take_photo_cb.f_loadPhoto = funcs->f_loadPhoto;
    g_web_take_photo_cb.f_takePhoto = funcs->f_takePhoto;
    g_web_take_photo_cb.f_takePhotoLock = funcs->f_takePhotoLock;
    g_web_take_photo_cb.f_takePhotoUnlock = funcs->f_takePhotoUnlock;
}


STATIC void webAddNumberToObject(cJSON *object, char *itemName, int32_t number)
{
    char numberStr[40] = {0};

    snprintf(numberStr, sizeof(numberStr), "%d", number);
    cJSON_AddStringToObject(object, itemName, numberStr);
}
#ifndef USE_EGS_SUMMARY_DATABASE
STATIC void webEgsCardJsonDataCreat(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return ;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsCardInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_SUMMARY_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", egsCardListTotalGet());

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        cardDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(cardDataItem, "type", searchResult->result[i+1]);
        cJSON_AddStringToObject(cardDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+3]);
        cJSON_AddStringToObject(cardDataItem, "times", searchResult->result[i+4]);
        cJSON_AddStringToObject(cardDataItem, "relay", searchResult->result[i+5]);
        cJSON_AddStringToObject(cardDataItem, "profile", searchResult->result[i+6]);
		cJSON_AddStringToObject(cardDataItem, "number", searchResult->result[i+7]);
        cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+8]);
        
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }

    egsSearchResultFree(searchResult);
    
}

STATIC void webEgsPswdJsonDataCreat(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsPwdInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_PWD_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", egsPwdListTotalGet());
    
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        cardDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(cardDataItem, "type", searchResult->result[i+1]);
        cJSON_AddStringToObject(cardDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+3]);
        cJSON_AddStringToObject(cardDataItem, "times", searchResult->result[i+4]);
        cJSON_AddStringToObject(cardDataItem, "relay", searchResult->result[i+5]);
        cJSON_AddStringToObject(cardDataItem, "profile", searchResult->result[i+6]);
        cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+7]);
        cJSON_AddStringToObject(cardDataItem, "number", searchResult->result[i+8]);
        cJSON_AddStringToObject(cardDataItem, "password", searchResult->result[i+9]);
        cJSON_AddStringToObject(cardDataItem, "location", searchResult->result[i+12]);
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }

    egsSearchResultFree(searchResult);
    
}
#endif
STATIC void webEgsProfileJsonDataCreat(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsProfileInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_PROFILE_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", egsProfileListTotalGet());

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        cardDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(cardDataItem, "type", searchResult->result[i+1]);
        cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+2]);
        cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+3]);
        cJSON_AddStringToObject(cardDataItem, "data", searchResult->result[i+4]);
        cJSON_AddStringToObject(cardDataItem, "sTime", searchResult->result[i+5]);
        cJSON_AddStringToObject(cardDataItem, "eTime", searchResult->result[i+6]);
        cJSON_AddStringToObject(cardDataItem, "source", searchResult->result[i+7]);

        cJSON_AddItemToArray(dataItem, cardDataItem);
    }

    egsSearchResultFree(searchResult);
    
}

STATIC void webEgsDoorLogsJsonDataCreat(cJSON *responseData, int32_t type, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;
    int32_t total = 0;
    int32_t maxId = -1;
    int32_t pageSum = 0;
    int32_t lastNum = -1;
    char sql[WEB_PRODUCT_BUFFER_LEN_128_BYTES] = {0};
    
    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = relayLogsInfoWebDisplay(type,pagecount,(page-1)*pagecount,&total);
    
    if (NULL==searchResult)
    {
        return;
    }

    if (type != RELAY_AI_DETECT_TABLE && type != RELAY_AV_RECORD_TABLE)
    {
        if (RELAY_LOGS_COLUMN_NUM != searchResult->column)
        {
            relayLogsSearchResultFree(searchResult);
            return;
        }
        uParaAddInt(&responseData, "total", total);
        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            cardDataItem = cJSON_CreateObject();
            cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
            cJSON_AddStringToObject(cardDataItem, "relay", searchResult->result[i+1]);
            cJSON_AddStringToObject(cardDataItem, "openType", searchResult->result[i+2]);
            cJSON_AddStringToObject(cardDataItem, "openResult", searchResult->result[i+3]);
            cJSON_AddStringToObject(cardDataItem, "openTime", searchResult->result[i+4]);
            cJSON_AddStringToObject(cardDataItem, "userName", searchResult->result[i+5]);
            cJSON_AddStringToObject(cardDataItem, "extra", searchResult->result[i+6]);
            //webEgsFacePictureDataAddToJson(cardDataItem, searchResult->result[i+7], "picture1");
            //webEgsFacePictureDataAddToJson(cardDataItem, searchResult->result[i+8], "picture2");
            cJSON_AddStringToObject(cardDataItem, "picture1", searchResult->result[i+7]);	
            cJSON_AddStringToObject(cardDataItem, "picture2", searchResult->result[i+8]);
            cJSON_AddStringToObject(cardDataItem, "status", searchResult->result[i+9]);
            cJSON_AddStringToObject(cardDataItem, "reason", searchResult->result[i+10]);
            cJSON_AddItemToArray(dataItem, cardDataItem);
        }
        
    }
    else if (RELAY_AV_RECORD_TABLE == type)
    {
        if (AV_RECORD_LOGS_COLUMN_NUM != searchResult->column)
        {
            relayLogsSearchResultFree(searchResult);
            return;
        }
        uParaAddInt(&responseData, "total", total);
        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            cardDataItem = cJSON_CreateObject();
            cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
            cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+AV_RECORD_LOGS_TIME_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "fileName", searchResult->result[i+AV_RECORD_LOGS_FILE_NAME_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "source", searchResult->result[i+AV_RECORD_LOGS_SOURCE_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "localPath", searchResult->result[i+AV_RECORD_LOGS_LOCAL_PATH_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "serverPath", searchResult->result[i+AV_RECORD_LOGS_SERVER_PATH_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "extra", searchResult->result[i+AV_RECORD_LOGS_EXTRA_DB_NUM]);

            cJSON_AddItemToArray(dataItem, cardDataItem);
        }

    }
    else
    {
        char path[128] = {0};
        if (AI_DETECT_LOGS_COLUMN_NUM != searchResult->column)
        {
            relayLogsSearchResultFree(searchResult);
            return;
        }
        uParaAddInt(&responseData, "total", total);
        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            cardDataItem = cJSON_CreateObject();
            cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
            cJSON_AddStringToObject(cardDataItem, "type", searchResult->result[i+AI_DETECT_LOGS_TYPE_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "result", searchResult->result[i+AI_DETECT_LOGS_RESULT_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+AI_DETECT_LOGS_TIME_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "source", searchResult->result[i+AI_DETECT_LOGS_SOURCE_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "picturePath", searchResult->result[i+AI_DETECT_LOGS_CURRENT_PIC_DB_NUM]);
            cJSON_AddStringToObject(cardDataItem, "extra", searchResult->result[i+AI_DETECT_LOGS_EXTRA_DB_NUM]);

            cJSON_AddItemToArray(dataItem, cardDataItem);
        }
        
    }
    
    relayLogsSearchResultFree(searchResult);
}

static void webEgsFacePictureDataAddToJson(cJSON *array, char *picturePath, char *picture)
{
    int32_t length = 0;
    int fd;
    cJSON * item = NULL;
    char *pic = NULL;
    char *b64Buf = NULL;
    struct stat fileBuf;

    if (NULL==array || NULL==picturePath)
    {
        return ;
    }

    if (0 == strlen(picturePath))
    {
        return;
    }
    
    if (stat(picturePath, &fileBuf) != 0)
    {
        return ;
    }

    if (fileBuf.st_size == 0)
    {
        return ;
    }

    pic = uMalloc(fileBuf.st_size);
    if (pic == NULL)
    {
        return ;
    }

    b64Buf = uMalloc(fileBuf.st_size * 2);
    if (b64Buf == NULL)
    {
        uFree(pic);
        return ;
    }


    fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);	
    length = read(fd, pic, fileBuf.st_size);
	
    if (length <= 0)
    {	    
        close(fd);
        uFree(pic);
        uFree(b64Buf);
        return ;
    }
	snprintf(b64Buf, fileBuf.st_size * 2, "%s", "data:image/jpeg;base64,");
	
    uB64_ntop(pic, length, b64Buf+strlen("data:image/jpeg;base64,"),fileBuf.st_size*2-strlen("data:image/jpeg;base64,"));	
	uFree(pic);
	
    cJSON_AddStringToObject(array, picture, b64Buf);	
	uFree(b64Buf);

    close(fd);
    return ;
}
#ifndef USE_EGS_SUMMARY_DATABASE
STATIC void webEgsFaceJsonDataCreat(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsFaceInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_FACE_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", egsFaceListTotalGet());

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        
        cardDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(cardDataItem, "mode", searchResult->result[i+1]);
        cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+2]);
        cJSON_AddStringToObject(cardDataItem, "times", searchResult->result[i+3]);
        cJSON_AddStringToObject(cardDataItem, "relay", searchResult->result[i+4]);
        cJSON_AddStringToObject(cardDataItem, "profile", searchResult->result[i+5]);
        cJSON_AddStringToObject(cardDataItem, "faceId", searchResult->result[i+6]);
		//人像只需要传图片路径，由浏览器请求图片
		//webEgsFacePictureDataAddToJson(cardDataItem, searchResult->result[i+7], "picture");
        cJSON_AddStringToObject(cardDataItem, "picture", searchResult->result[i+7]);	
		
        /*feature*/
        cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+9]);	
        cJSON_AddStringToObject(cardDataItem, "source", searchResult->result[i+10]);
        
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }

    egsSearchResultFree(searchResult);
    
}
#endif
STATIC void webEgsPersonJsonDataCreat(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *personDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsSummaryInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_SUMMARY_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", egsSummaryListTotalGet());
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        
        personDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(personDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(personDataItem, "name", searchResult->result[i+1]);
        cJSON_AddStringToObject(personDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(personDataItem, "times", searchResult->result[i+3]);
        cJSON_AddStringToObject(personDataItem, "relay", searchResult->result[i+4]);
        cJSON_AddStringToObject(personDataItem, "profile", searchResult->result[i+5]);
        cJSON_AddStringToObject(personDataItem, "issuingTime", searchResult->result[i+6]);
        cJSON_AddStringToObject(personDataItem, "source", searchResult->result[i+7]);		
        cJSON_AddStringToObject(personDataItem, "cardType", searchResult->result[i+10]);
        cJSON_AddStringToObject(personDataItem, "cardId", searchResult->result[i+11]);
        cJSON_AddStringToObject(personDataItem, "pwdType", searchResult->result[i+12]);
        cJSON_AddStringToObject(personDataItem, "number", searchResult->result[i+13]);
        cJSON_AddStringToObject(personDataItem, "callForward", searchResult->result[i+14]);
        cJSON_AddStringToObject(personDataItem, "password", searchResult->result[i+15]);
        cJSON_AddStringToObject(personDataItem, "location", searchResult->result[i+16]);
        cJSON_AddStringToObject(personDataItem, "faceId", searchResult->result[i+17]);
        cJSON_AddStringToObject(personDataItem, "picture", searchResult->result[i+18]);
        cJSON_AddItemToArray(dataItem, personDataItem);
    }
    egsSearchResultFree(searchResult);
    return;
}

STATIC status_t webEgsFacePhotoJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    cJSON *cardDataItem = NULL;
    char *photoData = NULL;
    char photoPath[256] = {0};
    char cmdStr[256] = {0};
    int32_t length = 0;
    int32_t fd = 0;
    time_t activeTime;
    DIR *dp = NULL;

    if (NULL == responseData)
    {
        return EGS_FP_ERROR_COMMON;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    cardDataItem = cJSON_CreateObject();
 	//调用获取拍照信息接口，返回照片数据 photoData, length
 	#if 0
    //测试的photoData
	photoData = uMalloc(100);
	snprintf(photoData, 100, "%s", "ascqwcqwcqwoijoijhoh");
	length = strlen(photoData);
    #else

    if(g_web_take_photo_cb.f_takePhotoLock) 
    {
        g_web_take_photo_cb.f_takePhotoLock;
    }

    if(g_web_take_photo_cb.f_loadPhoto)
    {
        length = g_web_take_photo_cb.f_loadPhoto(&photoData);
    }
	#endif
    if (length <= 0 || NULL==photoData)
    {
        if(g_web_take_photo_cb.f_takePhotoUnlock) 
        {
            g_web_take_photo_cb.f_takePhotoUnlock;
        }
        return EGS_FP_ERROR_NO_FACE;
    }

    //目录不存在则创建
    dp = opendir(EGS_PICTURE_PHOTO_PATH);
    if (!dp) 
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "mkdir -p %s", EGS_PICTURE_PHOTO_PATH);
        osaSystem(cmdStr);
    }
    else
    {
        closedir(dp);
    }

    //清空文件
    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "rm -f %s/*", EGS_PICTURE_PHOTO_PATH);
    osaSystem(cmdStr);
    osaSystem("sync");

    activeTime = time(NULL);
    snprintf(photoPath, sizeof(photoPath), "%s/%d.jpg", EGS_PICTURE_PHOTO_PATH, activeTime);
    fd = open(photoPath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
    if (fd < 0)
    {
        if(g_web_take_photo_cb.f_takePhotoUnlock) 
        {
            g_web_take_photo_cb.f_takePhotoUnlock;
        }
        
        return ERROR;
    }

    //写入新图片数据
    write(fd, photoData, length);
    close(fd);

    cJSON_AddStringToObject(cardDataItem, "picture", photoPath);
    cJSON_AddItemToArray(dataItem, cardDataItem);

    if(g_web_take_photo_cb.f_takePhotoUnlock) 
    {
        g_web_take_photo_cb.f_takePhotoUnlock;
    }

    return OK;
}

STATIC void webRelayInfoJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    char value[64] = {0};
    char ncItemName[128];
    egsLockStatus_e status = 0;
    int32_t egsStatus = -1;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);	
	
	
    ncGetValue("cfg.sysInfo.DoorNums", value, sizeof(value));
    numbers = atoi(value);
    uParaAddInt(&responseData, "total", numbers);
    for(i=1; i<=numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(ncItemName, 0, sizeof(ncItemName));
        memset(value, 0, sizeof(value));
        snprintf(ncItemName, sizeof(ncItemName), "cfg.Doorphone.sensor%d.EnableCheck", i);
        ncGetValue(ncItemName, value, sizeof(value));
        cJSON_AddStringToObject(cardDataItem, "enableCheck", value);
		
        memset(ncItemName, 0, sizeof(ncItemName));
        memset(value, 0, sizeof(value));
        snprintf(ncItemName, sizeof(ncItemName), "cfg.Doorphone.sensor%d.CheckDelay", i);
        ncGetValue(ncItemName, value, sizeof(value));
        cJSON_AddStringToObject(cardDataItem, "checkDelay", value);

        memset(value, 0, sizeof(value));
        status = egsRelayStatus(i-1);
        if (EGS_LOCK_STAUS_OPEN==status)
        {
            snprintf(value, sizeof(value), "1");
        }
        else if (EGS_LOCK_STAUS_CLOSED==status)
        {
            snprintf(value, sizeof(value), "0");
        }
        else
        {
            snprintf(value, sizeof(value), "-1");
        }
        
        cJSON_AddStringToObject(cardDataItem, "relayStatus", value);

        memset(value, 0, sizeof(value));
        status = egsDoorSensorStatus(i-1);
        if (EGS_LOCK_STAUS_OPEN==status)
        {
            snprintf(value, sizeof(value), "1");
        }
        else if (EGS_LOCK_STAUS_CLOSED==status)
        {
            snprintf(value, sizeof(value), "0");
        }
        else
        {
            snprintf(value, sizeof(value), "-1");
        }
        cJSON_AddStringToObject(cardDataItem, "sensorStatus", value);
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
    
    
    egsStatus = egsStatusGet();
    if (egsStatus == EGS_STATUS_CARD_ADD || egsStatus == EGS_STATUS_CARD_DEL)
    {
        snprintf(value, sizeof(value), "%d", egsStatus);
    }
    else
    {
        snprintf(value, sizeof(value), "0");
    }
    cJSON_AddStringToObject(responseData, "cardReaderMode", value);
    
}

STATIC void webConnectionStateJsonDataCreat(cJSON *responseData)
{
    int fd = 0;
    cJSON *root = NULL;
    cJSON *msgItem = NULL;
    cJSON *dataItem = NULL;
    cJSON *status = NULL;
    char *url[128] = {0};
    char buf[32] = {0};
    uint32_t activeIp = 0;
    uint32_t readLen = 0;
    char stateStr[8] = {0};
    char strInfo[128] = {0};

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "data", &dataItem);

    activeIp = nmGetActiveIp(NULL);
    imInetNtoa(activeIp, buf, sizeof(buf));
    snprintf(url, sizeof(url), "http://%s:8888/v1/api/mqtt_status",buf);
#ifdef __PLATFORM_MASTER_V4__
    fd = curlClientReadOpen((const char *)url, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
#else
    fd = curlClientReadOpen((const char *)url, NULL, NULL, NULL, NULL, NULL, NULL);
#endif
    if (fd >= 0)
    {
        readLen = uSocketReadNormalData(fd, strInfo, sizeof(strInfo));
        close(fd);
        fd = 0;
    }

    if (readLen > 0)
    {
        root = cJSON_Parse(strInfo);
        if (root)
        {
            msgItem = cJSON_GetObjectItem(root, "msg");
            status = cJSON_GetObjectItem(msgItem, "status");

            snprintf(stateStr, sizeof(stateStr), "%d", status->type);
            uParaAddString(&dataItem, "connectionStatus", stateStr);
        }
    }
    cJSON_Delete(root);
}
#ifndef USE_EGS_SUMMARY_DATABASE
STATIC void webSearchFaceInfoJsonDataCreat(cJSON *responseData,char *searchValue,
                                            int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *faceDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return ;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsFaceInfoQuery(searchValue,&total,pagecount,(page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_FACE_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }
    uParaAddInt(&responseData, "total", total);
    
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        faceDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(faceDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(faceDataItem, "mode", searchResult->result[i+1]);
        cJSON_AddStringToObject(faceDataItem, "issuingTime", searchResult->result[i+2]);
        cJSON_AddStringToObject(faceDataItem, "times", searchResult->result[i+3]);
        cJSON_AddStringToObject(faceDataItem, "relay", searchResult->result[i+4]);
        cJSON_AddStringToObject(faceDataItem, "profile", searchResult->result[i+5]);
        cJSON_AddStringToObject(faceDataItem, "faceId", searchResult->result[i+6]);

        cJSON_AddStringToObject(faceDataItem, "picture", searchResult->result[i+7]);	
		
        /*feature*/
        cJSON_AddStringToObject(faceDataItem, "name", searchResult->result[i+9]);	
        cJSON_AddStringToObject(faceDataItem, "source", searchResult->result[i+10]);
        
        cJSON_AddItemToArray(dataItem, faceDataItem);
    }

    egsSearchResultFree(searchResult);
}
STATIC void webSearchCardInfoJsonDataCreat(cJSON *responseData,char * searchType,char *searchValue,
                                            int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return ;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsCardInfoQuery(searchType,searchValue,&total,pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_SUMMARY_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }
    uParaAddInt(&responseData, "total", total);
    
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        cardDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(cardDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(cardDataItem, "type", searchResult->result[i+1]);
        cJSON_AddStringToObject(cardDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(cardDataItem, "issuingTime", searchResult->result[i+3]);
        cJSON_AddStringToObject(cardDataItem, "times", searchResult->result[i+4]);
        cJSON_AddStringToObject(cardDataItem, "relay", searchResult->result[i+5]);
        cJSON_AddStringToObject(cardDataItem, "profile", searchResult->result[i+6]);
		cJSON_AddStringToObject(cardDataItem, "number", searchResult->result[i+7]);
        cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+8]);
        
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }

    egsSearchResultFree(searchResult);
}

STATIC void webSearchPwdInfoJsonDataCreat(cJSON *responseData,char * searchType,char *searchValue,
                                            int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *PwdDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return ;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsPwdInfoQuery(searchType,searchValue,&total,pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_PWD_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }
    uParaAddInt(&responseData, "total", total);
    
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        PwdDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(PwdDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(PwdDataItem, "type", searchResult->result[i+1]);
        cJSON_AddStringToObject(PwdDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(PwdDataItem, "issuingTime", searchResult->result[i+3]);
        cJSON_AddStringToObject(PwdDataItem, "times", searchResult->result[i+4]);
        cJSON_AddStringToObject(PwdDataItem, "relay", searchResult->result[i+5]);
        cJSON_AddStringToObject(PwdDataItem, "profile", searchResult->result[i+6]);
        cJSON_AddStringToObject(PwdDataItem, "name", searchResult->result[i+7]);
        cJSON_AddStringToObject(PwdDataItem, "number", searchResult->result[i+8]);
        cJSON_AddStringToObject(PwdDataItem, "password", searchResult->result[i+9]);
        
        cJSON_AddItemToArray(dataItem, PwdDataItem);
    }

    egsSearchResultFree(searchResult);
}
#endif
STATIC void webSearchPersonInfoJsonDataCreat(cJSON *responseData,char * searchType,char *searchValue,
                                            int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *PersonDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return ;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = egsPersonInfoQuery(searchType,searchValue,&total,pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (EGS_SUMMARY_COLUMN_NUM != searchResult->column)
    {
        egsSearchResultFree(searchResult);
        return;
    }
    uParaAddInt(&responseData, "total", total);
    
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        PersonDataItem = cJSON_CreateObject();
        
        cJSON_AddStringToObject(PersonDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(PersonDataItem, "name", searchResult->result[i+1]);
        cJSON_AddStringToObject(PersonDataItem, "mode", searchResult->result[i+2]);
        cJSON_AddStringToObject(PersonDataItem, "times", searchResult->result[i+3]);
        cJSON_AddStringToObject(PersonDataItem, "relay", searchResult->result[i+4]);
        cJSON_AddStringToObject(PersonDataItem, "profile", searchResult->result[i+5]);
        cJSON_AddStringToObject(PersonDataItem, "issuingTime", searchResult->result[i+6]);
        cJSON_AddStringToObject(PersonDataItem, "source", searchResult->result[i+7]);		
        cJSON_AddStringToObject(PersonDataItem, "cardType", searchResult->result[i+10]);
        cJSON_AddStringToObject(PersonDataItem, "cardId", searchResult->result[i+11]);
        cJSON_AddStringToObject(PersonDataItem, "pwdType", searchResult->result[i+12]);
        cJSON_AddStringToObject(PersonDataItem, "number", searchResult->result[i+13]);
        cJSON_AddStringToObject(PersonDataItem, "callForward", searchResult->result[i+14]);
        cJSON_AddStringToObject(PersonDataItem, "password", searchResult->result[i+15]);
        cJSON_AddStringToObject(PersonDataItem, "location", searchResult->result[i+16]);
        cJSON_AddStringToObject(PersonDataItem, "faceId", searchResult->result[i+17]);
        cJSON_AddStringToObject(PersonDataItem, "picture", searchResult->result[i+18]);
        cJSON_AddStringToObject(PersonDataItem, "floor", searchResult->result[i+22]);
        
        cJSON_AddItemToArray(dataItem, PersonDataItem);
    }
    // char *strData = cJSON_Print(dataItem);

    egsSearchResultFree(searchResult);
}

STATIC void webKeywordListJsonDataCreate(cJSON *responseData)
{
    int32_t keywordListNum = 0;
    int32_t keywordListIndex = 0;
    cJSON *dataItem = NULL;
    cJSON *keywordListDataItem = NULL;
    vSotKeywordTriggerListConfig_t *keywordListInfo = NULL;

    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    keywordListNum = keywordTriggerListTotalNumberGet();
    uParaAddInt(&responseData, "total", keywordListNum);

    for (keywordListIndex = 0; keywordListIndex < keywordListNum; keywordListIndex++)
    {
        keywordListDataItem = cJSON_CreateObject();

        keywordListInfo = keywordConfigInfoGetByIndex(keywordListIndex);
        if (NULL == keywordListInfo)
        {
            cJSON_Delete(keywordListDataItem);
            return ;
        }

        cJSON_AddNumberToObject(keywordListDataItem, "id", keywordListIndex + 1);
        cJSON_AddStringToObject(keywordListDataItem, "triggerType", keywordListInfo->triggerTypes);
        cJSON_AddStringToObject(keywordListDataItem, "triggerAction", keywordListInfo->triggerActions);

        cJSON_AddItemToArray(dataItem, keywordListDataItem);
    }
}
STATIC void webKeywordLogsJsonDataCreate(cJSON *responseData, int32_t page, int32_t pagecount)
{
    sDbResult_t *searchResult = NULL;
    cJSON *keywordLogsDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;

    if (NULL == responseData)
    {
        return;
    }
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    searchResult = keywordLogsInfoSearch(pagecount, (page-1)*pagecount);
    if (NULL==searchResult)
    {
        return;
    }

    if (KEYWORD_LOGS_COLUMN_NUM != searchResult->column)
    {
        keywordLogsSearchResultFree(searchResult);
        return;
    }

    uParaAddInt(&responseData, "total", keywordLogsDbListTotalGet());
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        keywordLogsDataItem = cJSON_CreateObject();

        cJSON_AddStringToObject(keywordLogsDataItem, "id", searchResult->result[i]);
        cJSON_AddStringToObject(keywordLogsDataItem, "triggerType", searchResult->result[i+1]);
        cJSON_AddStringToObject(keywordLogsDataItem, "triggerAction", searchResult->result[i+2]);
        cJSON_AddStringToObject(keywordLogsDataItem, "issuingTime", searchResult->result[i+3]);

        cJSON_AddItemToArray(dataItem, keywordLogsDataItem);
    }

    keywordLogsSearchResultFree(searchResult);
}

STATIC int mtHttpProductGetDataProcess(int32_t socket, const char *clientIp, char *query)
{
    ulist_t *queryList = NULL;
    char listType[40] = {0};
    char page[40] = {0};
    char pagecount[40] = {0};
    char searchType[40] = {0};
    char searchVal[40] = {0};
    cJSON *responseData = NULL;
    char *strData = NULL;
    char msgLenStr[8] = {0};
    int pageInt = 1;
    int countInt = 1;
    EgsFacePhotoError_e errorCode = OK;

    if (query == NULL)
    {
        return -1;
    }
    else
    {
        queryList = uParaUrlQuery(query);
        if (NULL == queryList)
        {
            return -1;
        }
        else
        {
            uParaQueryValueGet(queryList, "type", listType, sizeof(listType));
            uParaQueryValueGet(queryList, "page", page, sizeof(page));
            uParaQueryValueGet(queryList, "pagecount", pagecount, sizeof(pagecount));

            pageInt = atoi(page);
            countInt = atoi(pagecount);
            if (pageInt <= 0)
            {
                pageInt = 1;
            }

            if (countInt <= 0)
            {
                countInt = 1;
            }
        }
    }

    responseData = cJSON_CreateObject();
    if (NULL==responseData)
    {
        uParaUrlQueryListDestroy(queryList);
        return -1;
    }
    
    if(0==strcmp(listType,"egsCard"))
    {
        #ifndef USE_EGS_SUMMARY_DATABASE
        webEgsCardJsonDataCreat(responseData, pageInt, countInt);
        #endif
    }
    else if(0==strcmp(listType,"egsPassword"))
    {
        #ifndef USE_EGS_SUMMARY_DATABASE
        webEgsPswdJsonDataCreat(responseData, pageInt, countInt);
        #endif
    }
    else if(0==strcmp(listType,"egsProfile"))
    {
        webEgsProfileJsonDataCreat(responseData, pageInt, countInt);
    }
    else if(0==strcmp(listType,"doorLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, RELAY_LOGS_NORMAL_TABLE, pageInt, countInt);
    }
    else if(0==strcmp(listType,"passLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, RELAY_LOGS_PASS_TABLE, pageInt, countInt);
    }
    else if(0==strcmp(listType,"strangerLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, RELAY_LOGS_STRANGER_TABLE, pageInt, countInt);
    }
    else if(0==strcmp(listType,"egsFace"))
    {
        #ifndef USE_EGS_SUMMARY_DATABASE
        webEgsFaceJsonDataCreat(responseData, pageInt, countInt);
        #endif
    }
    else if(0==strcmp(listType,"egsFacePhoto"))
    {
        errorCode = webEgsFacePhotoJsonDataCreat(responseData);
    }
    else if(0==strcmp(listType,"egsPerson"))
    {
        webEgsPersonJsonDataCreat(responseData, pageInt, countInt);
    }
    else if(0==strcmp(listType,"relayInfo"))
    {
        webRelayInfoJsonDataCreat(responseData);
    }
    else if (0==strcmp(listType,"platformAccess"))
    {
        webConnectionStateJsonDataCreat(responseData);
    }
    else if(0==strcmp(listType,"cardReaderWorkingMode"))
    {
        char mode[40] = {0};
        int32_t egsStatus = egsStatusGet();
        int intMode = 0;
        
        uParaQueryValueGet(queryList, "Mode", mode, sizeof(mode));
        printf("----------cardReaderWorkingMode----------[%s]\n", mode);
        intMode = atoi(mode);
		if (egsStatus != intMode)
        {
            errorCode = egsInformStatusUpdate(intMode);
        }
    }
    else if(0==strcmp(listType,"tamperReset"))
    {
        int32_t num = 0;
        
        num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE);
        if (1 == num)
        {
            errorCode = imSecurityTamperResetRequest();
        }
        else
        {
            errorCode = OK;
        }
    }
    #ifndef USE_EGS_SUMMARY_DATABASE
    else if(0==strcmp(listType,"searchFace"))
    {
        uParaQueryValueGet(queryList, "searchVal", searchVal, sizeof(searchVal));
        webSearchFaceInfoJsonDataCreat(responseData,searchVal,pageInt, countInt);
    }
    else if(0==strcmp(listType,"searchCard"))
    {
        uParaQueryValueGet(queryList, "searchType", searchType, sizeof(searchType));
        uParaQueryValueGet(queryList, "searchVal", searchVal, sizeof(searchVal));
        webSearchCardInfoJsonDataCreat(responseData,searchType,searchVal,pageInt, countInt);
    }
    else if(0==strcmp(listType,"searchPwd"))
    {
        uParaQueryValueGet(queryList, "searchType", searchType, sizeof(searchType));
        uParaQueryValueGet(queryList, "searchVal", searchVal, sizeof(searchVal));
        webSearchPwdInfoJsonDataCreat(responseData,searchType,searchVal,pageInt, countInt);
    }
    #endif
    else if(0==strcmp(listType,"searchPerson"))
    {
        uParaQueryValueGet(queryList, "searchType", searchType, sizeof(searchType));
        uParaQueryValueGet(queryList, "searchVal", searchVal, sizeof(searchVal));
        webSearchPersonInfoJsonDataCreat(responseData,searchType,searchVal,pageInt, countInt);
    }
    else if(0==strcmp(listType,"aiDetectLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, RELAY_AI_DETECT_TABLE, pageInt, countInt);
    }
    else if (0 == strcmp(listType, "keywordList"))
    {
        webKeywordListJsonDataCreate(responseData);
    }
    else if (0 == strcmp(listType, "keywordLogs"))
    {
        webKeywordLogsJsonDataCreate(responseData, pageInt, countInt);
    }
    else if (0 == strcmp(listType, "avRecordLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, RELAY_AV_RECORD_TABLE, pageInt, countInt);
    }
    else
    {
        cJSON_Delete(responseData);
        uParaUrlQueryListDestroy(queryList);
        return 0;
    }

    if (errorCode == OK)
    {
        uParaAddString(&responseData, "Result", "OK");
    }
    else
    {
        uParaAddString(&responseData, "Result", "ERROR");
    }
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", errorCode);
    uParaAddString(&responseData, "errorCode", msgLenStr);
    
    strData = cJSON_Print(responseData);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData?strData:""));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strData?strData:"", strlen(strData?strData:""));

    cJSON_Delete(responseData);
    uFree(strData);
    uParaUrlQueryListDestroy(queryList);
    return 0;
}



/**
 * @brief 网页功能性按键类型定义
 */
typedef enum webButtonType_e
{
    WEB_BUTTON_TYPE_INVALID = -1,	   //无效按键
    WEB_BUTTON_TYPE_SUBMIT = 0,	   //提交按钮
    WEB_BUTTON_TYPE_DELETE,	   //删除按钮
    WEB_BUTTON_TYPE_DELETE_ALL,	   //删除全部
    WEB_BUTTON_TYPE_ADD,	   //添加按钮
    WEB_BUTTON_TYPE_MODIFY,	   //修改按钮
    WEB_BUTTON_TYPE_REBOOT,	   //重启按钮
    WEB_BUTTON_TYPE_SELSET_CLEAR,	   //清除按钮
    WEB_BUTTON_TYPE_LOGOUT,	   //退出按钮
    WEB_BUTTON_TYPE_DIAL,	   //拨号按钮
    WEB_BUTTON_TYPE_ADD_TO,	   //添加到
    WEB_BUTTON_TYPE_RESET,	   //恢复出厂
    WEB_BUTTON_TYPE_UPGRADE,	   //升级按钮
    WEB_BUTTON_TYPE_AUTO_PROVISION,	   //自动部署
    WEB_BUTTON_TYPE_HSM_EXT_CTRL,	   //
    WEB_BUTTON_TYPE_AUDITION,	   //
    WEB_BUTTON_TYPE_LOAD,	   //
    WEB_BUTTON_TYPE_PHOTO,	   //
    WEB_BUTTON_TYPE_RELAYCONTRO,     //

}webButtonType_e;


webButtonType_e webGetButtonTypeByResource(char *resource)
{
    char *buttonStr = NULL;
    int32_t len = 0;

    if (NULL == resource)
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    len = strlen("/api/product/jsonData/");
    if (0 != strncmp(resource, "/api/product/jsonData/", len))
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    buttonStr = resource + len;
    if (NULL == buttonStr)
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    if (0 == strcmp(buttonStr, "DefaultSubmit"))
        return WEB_BUTTON_TYPE_SUBMIT;
    else if (0 == strcmp(buttonStr, "DefaultDelete"))
        return WEB_BUTTON_TYPE_DELETE;
    else if (0 == strcmp(buttonStr, "DefaultDeleteAll"))
        return WEB_BUTTON_TYPE_DELETE_ALL;
    else if (0 == strcmp(buttonStr, "DefaultAdd"))
        return WEB_BUTTON_TYPE_ADD;
    else if (0 == strcmp(buttonStr, "DefaultModify"))
        return WEB_BUTTON_TYPE_MODIFY;
    else if (0 == strcmp(buttonStr, "DefaultReboot"))
        return WEB_BUTTON_TYPE_REBOOT;
    else if (0 == strcmp(buttonStr, "DefaultSelsetClear"))
        return WEB_BUTTON_TYPE_SELSET_CLEAR;
    else if (0 == strcmp(buttonStr, "DefaultLogout"))
        return WEB_BUTTON_TYPE_LOGOUT;
    else if (0 == strcmp(buttonStr, "AutoDialSubmit"))
        return WEB_BUTTON_TYPE_DIAL;
    else if (0 == strcmp(buttonStr, "AddTo"))
        return WEB_BUTTON_TYPE_ADD_TO;
    else if (0 == strcmp(buttonStr, "DefaultReset"))
        return WEB_BUTTON_TYPE_RESET;
    else if (0 == strcmp(buttonStr, "WebUpgrade"))
        return WEB_BUTTON_TYPE_UPGRADE;
    else if (0 == strcmp(buttonStr, "autoProvisionNow"))
        return WEB_BUTTON_TYPE_AUTO_PROVISION;
    else if (0 == strcmp(buttonStr, "HsmExtCtrl"))
        return WEB_BUTTON_TYPE_HSM_EXT_CTRL;
    else if (0 == strcmp(buttonStr, "DefaultAudition"))
        return WEB_BUTTON_TYPE_AUDITION;
    else if (0 == strcmp(buttonStr, "Photo"))
        return WEB_BUTTON_TYPE_PHOTO;
    else if (0 == strcmp(buttonStr, "Load"))
        return WEB_BUTTON_TYPE_LOAD;
    else if (0 == strcmp(buttonStr, "relayContro"))
        return WEB_BUTTON_TYPE_RELAYCONTRO;
    else
        return WEB_BUTTON_TYPE_INVALID;
}

static void getItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array)
{
    cJSON * item = NULL;
    
    if (NULL==itemName || NULL==value || NULL==array)
    {
        return ;
    }

    item = cJSON_GetObjectItem(array, itemName); 
    if (item && item->valuestring)
    {
        snprintf(value, length, "%s", item->valuestring);
    }

    return ;
}

#ifndef USE_EGS_SUMMARY_DATABASE
/* ----------------add------------ */
status_t webAddEsgCardByJson(cJSON *array, bool_t modify)
{
    egsCardInfo_t info;
    char lineStr[40] = {0};
    char typeStr[40] = {0};
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;

    if (NULL==array)
    {
        return -1;
    }
    
    if (cJSON_Array == array->type)
    {
        return webAddEsgCardByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsCardInfo_t));	
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
    info.status = atoi(modeStr);
    getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
    info.times = atoi(timeStr);
    getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
    info.relay = atoi(relayStr);
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("number", info.cardId, sizeof( info.cardId), array);
    getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
    info.issuingTime = time(NULL);

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            //addResult = egsCardInfoSetById(&info, id);
        }
    }
    else
    {
        //addResult = egsCardInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return addResult;
    }

    return OK;    
}

status_t webAddEgsPasswordByJson(cJSON *array, bool_t modify)
{
    egsPwdInfo_t info;
    char lineStr[40] = {0};
    char typeStr[40] = {0};
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;
    char* refId = NULL;

    if (NULL==array)
    {
        return -1;
    }

    if (cJSON_Array == array->type)
    {
        return webAddEgsPasswordByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsPwdInfo_t));	
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
    info.status = atoi(modeStr);
    getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
    info.times = atoi(timeStr);
    getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
    info.relay = atoi(relayStr);
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("number", info.number, sizeof( info.number), array);
    getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
    getItemValueFromObject("password", info.pwd, sizeof(info.pwd), array);
    getItemValueFromObject("location", info.location, sizeof(info.location), array);
    info.issuingTime = time(NULL);

    if(modify)
    {

        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            //refId = egsPwdRefldGetById(id);
            if (refId != NULL)
            {
                sprintf (info.refId, "%s", refId);
            }
            //addResult = egsPwdInfoSetById(&info, id);
        }
    }
    else
    {
        //addResult = egsPwdInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return addResult;
    }

    return OK;    
}
#endif
status_t webAddEgsProfileByJson(cJSON *array, bool_t modify)
{
    egsProfileInfo_t info;
    char typeStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;

    if (NULL==array)
    {
        return -1;
    }

    if (cJSON_Array == array->type)
    {
        return webAddEgsProfileByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsProfileInfo_t));	
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("data", info.date, sizeof(info.date), array);
    getItemValueFromObject("sTime", info.sTime, sizeof( info.sTime), array);
    getItemValueFromObject("eTime", info.eTime, sizeof(info.eTime), array);
    info.issuingTime = time(NULL);

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            addResult = egsProfileInfoSetById(&info, id);
        }
    }
    else
    {
        addResult = egsProfileInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return addResult;
    }

    return OK;    
}

static int webEgsFacePictureSave(cJSON *item, char *picturePath)
{
    int32_t length = 0;
    int32_t b64Len = 0;
    int fd;
    void *pic = NULL;

    if (NULL==item || NULL==picturePath)
    {
        return -1;
    }
 
    if (item && item->valuestring)
    {
        if (0 == strncasecmp(item->valuestring, "data:image/", strlen("data:image/")))
        {
            b64Len = strlen(item->valuestring);
            pic = uMalloc(b64Len);	
    		//printf("-------------11----------------------[%d]---\n", b64Len);
            length = uB64_pton(item->valuestring+strlen("data:image/jpeg;base64,"), (unsigned char *)pic, b64Len);
        
            fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
            write(fd, pic, length);
            close(fd);
            osaSystem("sync");
            uFree(pic);
            return 0;
        }
        else
        {
            char cmdStr[256] = {0};

            memset(cmdStr, 0, sizeof(cmdStr));
            snprintf(cmdStr, sizeof(cmdStr), "cp %s %s", item->valuestring, picturePath);
            osaSystem(cmdStr);
            osaSystem("sync");
            return 0;
        }
    }

    return -1;
}
#ifndef USE_EGS_SUMMARY_DATABASE
status_t webAddEgsFaceByJson(cJSON *array, bool_t modify)
{
    egsFaceInfo_t info;
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    char faceIdStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;
    struct timeval second;
    char fileName[FILE_PATH_LEN_MAX];

    if (NULL==array)
    {
        return -1;
    }

    if (cJSON_Array == array->type)
    {
        return webAddEgsFaceByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        char cmd[64];
        
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        osaSystem(cmd);
    }

    memset(&info, 0, sizeof(egsFaceInfo_t));	
    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            imTableExecResult_e res = 0;
            
            //根据id获取原有人像信息
            res = egsFaceInfoGetById(id, &info);
            if (IM_TABLE_SUCCESS == res)
            {
                getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
                info.relay = atoi(relayStr);
                getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
                info.status = atoi(modeStr);
                getItemValueFromObject("name", info.name, sizeof(info.name), array);
                getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
                info.issuingTime = time(NULL);
                getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
                info.times = atoi(timeStr);
                addResult = egsFaceInfoSetById(&info, id);
            }
            else
            {
                addResult = IM_TABLE_ERROR;
            }
        }
    }
    else
    {
        getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
        info.status = atoi(modeStr);
        getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
        info.times = atoi(timeStr);
        getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
        info.relay = atoi(relayStr);
        getItemValueFromObject("faceId", faceIdStr, sizeof(faceIdStr), array);
        //info.faceId = atoi(faceIdStr);
        getItemValueFromObject("name", info.name, sizeof(info.name), array);
        getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
        info.issuingTime = time(NULL);
        info.faceId = info.issuingTime;
        info.source = EGS_SOURCE_MANUAL_WEB;
        gettimeofday(&second,NULL);
        snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);

        //添加人像图片路径改为 绝对路径，需要产品根据需求修改下
        //sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info.picturePath);
        snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);

        addResult = webEgsFacePictureSave(array, info.picturePath);
        if(addResult < 0)
        {
            return addResult;
        }
        addResult = egsFaceInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return addResult;
    }

    return OK;    
}
#endif
status_t webAddEgsPersonByJson(cJSON *array, bool_t modify)
{
    egsSummaryInfo_t info;
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char cmdStr[64] = {0};
    char relayStr[40] = {0};
    char faceIdStr[40] = {0};
    char cardTypeStr[40] = {0};
    char pwdTypeStr[40] = {0};
    struct timeval second;
    char fileName[FILE_PATH_LEN_MAX];
    // char *strInfo = NULL;
    cJSON *item = NULL;
    cJSON *faceIdItem = NULL;
    int32_t facePictureDisplayMode = 0;

    if (NULL==array)
    {
        return -1;
    }
    
    //strInfo后面没用到
    // strInfo = cJSON_Print(array);

    if (cJSON_Array == array->type)
    {
        return webAddEgsPersonByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        char cmd[64];
        
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        osaSystem(cmd);
    }
    memset(&info, 0, sizeof(egsSummaryInfo_t));

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            imTableExecResult_e res = 0;
            
            //根据id获取原有人像信息
            res = egsSummaryInfoGetById(id, &info);
            if (IM_TABLE_SUCCESS == res)
            {
                getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
                info.relay = atoi(relayStr);
                getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
                info.status = atoi(modeStr);
                getItemValueFromObject("name", info.name, sizeof(info.name), array);
                getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
                info.issuingTime = time(NULL);
                getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
                getItemValueFromObject("cardType", cardTypeStr, sizeof(cardTypeStr), array);
                info.cardType = atoi(cardTypeStr);
                getItemValueFromObject("cardId", info.cardId, sizeof(info.cardId), array);
                getItemValueFromObject("pwdType", pwdTypeStr, sizeof(pwdTypeStr), array);
                info.pwdType = atoi(pwdTypeStr);
                getItemValueFromObject("password", info.pwd, sizeof(info.pwd), array);
                getItemValueFromObject("location", info.location, sizeof(info.location), array);
                getItemValueFromObject("number", info.number, sizeof(info.number), array);
                getItemValueFromObject("callForward", info.secNumber, sizeof(info.secNumber), array); 
                getItemValueFromObject("floor", info.floorAccess, sizeof(info.floorAccess), array); 
                info.times = atoi(timeStr);
                item = cJSON_GetObjectItem(array, "picture"); 
                faceIdItem = cJSON_GetObjectItem(array, "faceId");

                /* faceId与picture均为空：删除人像 */
                if (faceIdItem && faceIdItem->valuestring && 0 == strlen(faceIdItem->valuestring)
                    && item && item->valuestring && 0 == strlen(item->valuestring)
                    && info.faceId > 0)
                {
                    egsFacePicRemove(info.id);
                    info.faceId = 0;
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    memset(info.featurePath, 0, sizeof(info.featurePath));
                }

                if (item && item->valuestring && strlen(item->valuestring) > 0 && (0 == strncasecmp(item->valuestring, "data:image/", strlen("data:image/")) || 0 == strncasecmp(item->valuestring, EGS_PICTURE_PHOTO_PATH, strlen(EGS_PICTURE_PHOTO_PATH))))
                {
                    if (info.faceId)
                    {
                        egsFacePicRemove(info.id);
                    }
                    gettimeofday(&second,NULL);
                    snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
                    if (0 == info.faceId)
                    {
                        info.faceId = info.issuingTime;
                    }
                    snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);

                    addResult = webEgsFacePictureSave(item, info.picturePath);
                    if(addResult < 0)
                    {
                        return addResult;
                    }
                    if (egsFaceAdd(info.faceId, info.picturePath) == OK)
                    {
                        sprintf(info.featurePath ,"%s/%llu", EGS_FEATURE_PATH, info.faceId);
                    }
                    else
                    {
                        return IM_TABLE_ERROR;
                    }
                    facePictureDisplayMode = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);
                    if (FACE_PICTURE_NOT_DISPLAY == facePictureDisplayMode)//不显示人像图片
                    {
                        remove(info.picturePath);
                        memset(info.picturePath, 0, sizeof(info.picturePath));
                    }
                }
                addResult = egsSummaryInfoSetById(&info, id);
            }
            else
            {
                addResult = IM_TABLE_ERROR;
            }
        }
    }
    else
    {
        getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
        info.status = atoi(modeStr);
        getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
        info.times = atoi(timeStr);
        getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
        info.relay = atoi(relayStr);

        getItemValueFromObject("name", info.name, sizeof(info.name), array);
        getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
        getItemValueFromObject("cardType", cardTypeStr, sizeof(cardTypeStr), array);
        info.cardType = atoi(cardTypeStr);
        getItemValueFromObject("cardId", info.cardId, sizeof(info.cardId), array);
        getItemValueFromObject("pwdType", pwdTypeStr, sizeof(pwdTypeStr), array);
        info.pwdType = atoi(pwdTypeStr);
        getItemValueFromObject("password", info.pwd, sizeof(info.pwd), array);
        getItemValueFromObject("location", info.location, sizeof(info.location), array);
        getItemValueFromObject("number", info.number, sizeof(info.number), array);
        getItemValueFromObject("callForward", info.secNumber, sizeof(info.secNumber), array);
        getItemValueFromObject("floor", info.floorAccess, sizeof(info.floorAccess), array);
        item = cJSON_GetObjectItem(array, "picture"); 
        info.issuingTime = time(NULL);
        info.source = EGS_SOURCE_MANUAL_WEB;
        
        if (item && item->valuestring)
        {
            gettimeofday(&second,NULL);
            snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);

            info.faceId = info.issuingTime;
            //添加人像图片路径改为 绝对路径，需要产品根据需求修改下
            //sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info.picturePath);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);

            addResult = webEgsFacePictureSave(item, info.picturePath);
            if(addResult < 0)
            {
                return addResult;
            }
        }
        addResult = egsSummaryInfoAdd(&info);

        if(addResult < 0)
        {
            if (NULL != info.picturePath && strlen(info.picturePath) > 0)
            {
                remove(info.picturePath);
            }
        }
        else
        {
            memset(cmdStr, 0, sizeof(cmdStr));
            snprintf(cmdStr, sizeof(cmdStr), "rm -f %s/*", EGS_PICTURE_PHOTO_PATH);
            osaSystem(cmdStr);
            osaSystem("sync");
        }
    }

    if(addResult < 0)
    {
        return addResult;
    }

    return OK;

}

status_t webAddKeywordListByJson(cJSON *array, bool_t modify)
{
    char itemName[40];
    int32_t keywordIndex = 0;
    char triggerType[16] = {0};
    char triggerAction[64] = {0};
    char tempmessage[8] = {0};

    if (cJSON_Array == array->type)
    {
        return webAddKeywordListByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    if (modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        keywordIndex = atoi(tempmessage);
    }
    else
    {
        keywordIndex = configGroupAdd(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_TRIGGER_LIST);
        if (keywordIndex == ERROR)
        {
            return ERROR;
        }
    }

    getItemValueFromObject("triggerType", triggerType, sizeof(triggerType), array);
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_VSOT_KEYWORD_TRIGGER_PREFIX, keywordIndex, CONFIG_VSOT_KEYWORD_TRIGGER_TYPE);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_TRIGGER_LIST, itemName, triggerType);

    getItemValueFromObject("triggerAction", triggerAction, sizeof(triggerAction), array);
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_VSOT_KEYWORD_TRIGGER_PREFIX, keywordIndex, CONFIG_VSOT_KEYWORD_TRIGGER_ACTION);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_TRIGGER_LIST, itemName, triggerAction);

    configApplySave();
    return OK;
}

STATIC void webAddProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
        if (NULL==item)
        {
            return;
        }
        
        if (0 != strcmp(item->string, "subType"))
        {
            return;
        }
        #ifndef USE_EGS_SUMMARY_DATABASE
        if (0 == strcmp(item->valuestring, "egsCard"))
        {
            status = webAddEsgCardByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else if (0 == strcmp(item->valuestring, "egsPassword"))
        {
            status = webAddEgsPasswordByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else if (0 == strcmp(item->valuestring, "egsProfile"))
        {
            status = webAddEgsProfileByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else if (0 == strcmp(item->valuestring, "egsFace"))
        {
            status = webAddEgsFaceByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        #endif
        if (0 == strcmp(item->valuestring, "egsPerson"))
        {
            status = webAddEgsPersonByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else if (0 == strcmp(item->valuestring, "egsProfile"))
        {
            status = webAddEgsProfileByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else if (0 == strcmp(item->valuestring, "keywordList"))
        {
            status = webAddKeywordListByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else
        {

        }
        
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "ERROR");
    }
    cJSON_Delete(root);
}



/* ----------------modify------------ */
STATIC void webModifyProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
        if (NULL==item)
        {
            return;
        }

        if (0 != strcmp(item->string, "subType"))
        {
            return;
        }

        if (0 == strcmp(item->valuestring, "egsCard"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webAddEsgCardByJson(cJSON_GetArrayItem(root, 1), TRUE);
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsPassword"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webAddEgsPasswordByJson(cJSON_GetArrayItem(root, 1), TRUE);
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsProfile"))
        {
            status = webAddEgsProfileByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
        else if (0 == strcmp(item->valuestring, "egsFace"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webAddEgsFaceByJson(cJSON_GetArrayItem(root, 1), TRUE);
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsPerson"))
        {
            status = webAddEgsPersonByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
        else if (0 == strcmp(item->valuestring, "keywordList"))
        {
            status = webAddKeywordListByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "ERROR");
    }
    cJSON_Delete(root);
}


/* ----------------delete------------ */
status_t webDeleteSelectItem(cJSON *array, FUNCPTR deleteSelectItemCb)
{
    char itemStr[400] = {0};
    char *tmp = NULL;
    char *pColon = NULL;
    int32_t i = 0;

    if (NULL==array)
    {
        return -1408;
    }

    if (cJSON_Array == array->type)
    {
        return webDeleteSelectItem(cJSON_GetArrayItem(array, 0), (FUNCPTR)deleteSelectItemCb);
    }

    getItemValueFromObject("selectItem", itemStr, sizeof(itemStr), array);
    if(strlen(itemStr) <= 0)
    {
        return -1408;
    }

    pColon = strtok_r(itemStr,";",&tmp);
    while(pColon)
    {
        deleteSelectItemCb(atoi(pColon));
        i++;
        pColon = strtok_r(NULL,";",&tmp);
    }

    return OK;    
}

/*--------根据表的类型删除不同的门禁日志-----------*/ 
status_t webDeleteRelayLogSelectItem(cJSON *array, const char *tableName, FUNCPTR deleteSelectItemCb)
{
    char itemStr[400] = {0};
    char *tmp = NULL;
    char *pColon = NULL;
    int32_t i = 0;
    cJSON *item = NULL;

    if (NULL == array || NULL == tableName)
    {
        return -1408;
    }

    // 处理数组类型：遍历数组中的所有元素
    if (cJSON_Array == array->type)
    {
        cJSON_ArrayForEach(item, array)
        {
            status_t status = webDeleteRelayLogSelectItem(item, tableName, deleteSelectItemCb);
            if (OK != status)
            {
                return status; // 如果有错误立即返回
            }
        }
        return OK;
    }

    // 处理对象类型
    getItemValueFromObject("selectItem", itemStr, sizeof(itemStr), array);
    if(strlen(itemStr) <= 0)
    {
        return -1408;
    }

    // 处理分号分隔的ID列表
    pColon = strtok_r(itemStr, ";", &tmp);
    while(pColon)
    {
        // 传递表名和ID给回调函数
        deleteSelectItemCb(tableName, atoi(pColon));
        i++;
        pColon = strtok_r(NULL, ";", &tmp);
    }

    return OK;    
}

status_t webConfigGroupDeleteSelectItem(cJSON *array, FUNCPTR deleteSelectItemCb)
{
    int32_t i = 0;
    char itemStr[400] = {0};
    char *tmp = NULL;
    char *pColon = NULL;
    int32_t count = 0;
    char *tokens[64] = {0};

    if (NULL==array)
    {
        return -1408;
    }

    if (cJSON_Array == array->type)
    {
        return webConfigGroupDeleteSelectItem(cJSON_GetArrayItem(array, 0), (FUNCPTR)deleteSelectItemCb);
    }

    getItemValueFromObject("selectItem", itemStr, sizeof(itemStr), array);
    if(strlen(itemStr) <= 0)
    {
        return -1408;
    }

    pColon = strtok_r(itemStr,";",&tmp);
    while(pColon)
    {
        tokens[count++] = pColon;
        pColon = strtok_r(NULL,";",&tmp);
    }

    for (i = count - 1; i >= 0; i--)
    {
        deleteSelectItemCb(atoi(tokens[i]));
    }

    configApplySave();
    return OK;
}

STATIC void webDeleteProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = ERROR;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
        if (NULL == item || NULL == item->string || NULL == item->valuestring)
        {
            mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "ERROR");
            return;
        }
        
		if (0 != strcmp(item->string, "subType"))
		{
             mmiSendJsonErrorCode(sock, status, "ERROR");
			 return;
		}

        if (0 == strcmp(item->valuestring, "egsCard"))
		{
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsCardInfoDelById);
            #endif
		}
		else if (0 == strcmp(item->valuestring, "egsPassword"))
		{
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsPwdInfoDelById);
            #endif
        }
		else if (0 == strcmp(item->valuestring, "egsProfile"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsProfileInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "doorLogs"))
		{
            status = webDeleteRelayLogSelectItem(cJSON_GetArrayItem(root, 1), NORMAL_RELAY_LOGS_TABLE_NAME_STR, (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "passLogs"))
		{
            status = webDeleteRelayLogSelectItem(cJSON_GetArrayItem(root, 1), PASS_FACE_RELAY_LOGS_TABLE_NAME_STR, (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "strangerLogs"))
		{
            status = webDeleteRelayLogSelectItem(cJSON_GetArrayItem(root, 1), STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR, (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "egsFace"))
		{
            #ifndef USE_EGS_SUMMARY_DATABASE
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsFaceInfoDelById);
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsPerson"))
        {
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsSummaryInfoDelById);
        }
        else if (0 == strcmp(item->valuestring, "aiDetectLogs"))
        {
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)aiDetetcLogsInfoDelById);
        }
        else if (0 == strcmp(item->valuestring, "keywordList"))
        {
            status = webConfigGroupDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)keywordConfigDeleteByIndex);
        }
        else if (0 == strcmp(item->valuestring, "keywordLogs"))
        {
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)keywordLogsInfoDelById);
        }
        else if (0 == strcmp(item->valuestring, "avRecordLogs"))
        {
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)avRecordLogsInfoDelById);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "ERROR");
    }
    cJSON_Delete(root);
}



/* ----------------deleteAll------------ */
STATIC void webDeleteAllProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
        if (NULL==item)
        {
            return;
        }
        
        if (0 != strcmp(item->string, "subType"))
        {
            return;
        }

        if (0 == strcmp(item->valuestring, "egsCard"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            egsCardInfoDelAll();
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsPassword"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            egsPwdInfoDelAll();
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsProfile"))
        {
            egsProfileInfoDelAll();
        }
        else if (0 == strcmp(item->valuestring, "doorLogs"))
        {
            relayLogsInfoDelByType(RELAY_LOGS_NORMAL_TABLE);
        }
        else if (0 == strcmp(item->valuestring, "passLogs"))
        {
            relayLogsInfoDelByType(RELAY_LOGS_PASS_TABLE);
        }
        else if (0 == strcmp(item->valuestring, "strangerLogs"))
        {
            relayLogsInfoDelByType(RELAY_LOGS_STRANGER_TABLE);
        }
        else if (0 == strcmp(item->valuestring, "egsFace"))
        {
            #ifndef USE_EGS_SUMMARY_DATABASE
            egsFaceInfoDelAll();
            #endif
        }
        else if (0 == strcmp(item->valuestring, "egsPerson"))
        {
            egsSummaryInfoDelAllFilterServer();
        }
        else if (0 == strcmp(item->valuestring, "aiDetectLogs"))
        {
            relayLogsInfoDelByType(RELAY_AI_DETECT_TABLE);
        }
        else if (0 == strcmp(item->valuestring, "keywordLogs"))
        {
            keywordLogsInfoDelAll();
        }
        else if (0 == strcmp(item->valuestring, "avRecordLogs"))
        {
            relayLogsInfoDelByType(RELAY_AV_RECORD_TABLE);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status-VUE_ERROR_BASE, "ERROR");
    }
    cJSON_Delete(root);
}

STATIC status_t mtHttpProductPostDataProcess(mtHttpPostParam_t *param) 
{
    webButtonType_e buttonType = WEB_BUTTON_TYPE_INVALID;
    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    int32_t curCallChan = 0;
    if (NULL==param || NULL==param->data || 0==strlen(param->data))
    {
        return ERROR;
    }

    buttonType = webGetButtonTypeByResource(param->urlPath);
    switch(buttonType)
    {
        case WEB_BUTTON_TYPE_DELETE:
        {
            webDeleteProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_DELETE_ALL:
        {
            webDeleteAllProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_ADD:
        {
            webAddProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_MODIFY:
        {
            webModifyProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_PHOTO:
        {
            //调用接口通知拍照
            curCallChan = imCallCallInfoGetCurrentChan();
            curCallState = imCallCallInfoGetCallState(curCallChan);
            curAppState = imAppGetCurrentState();
            printf("------------photo-----------start---\n");
            if(IMCORE_APP_STATE_IDLE == curAppState && CALL_STATE_IDLE == curCallState && g_web_take_photo_cb.f_takePhoto)
            {
                if(g_web_take_photo_cb.f_takePhotoLock) 
                {
                    g_web_take_photo_cb.f_takePhotoLock;
                }
                
                if (OK == g_web_take_photo_cb.f_takePhoto())
                {
                    mmiSendJsonErrorCode(param->sock, 0-VUE_ERROR_BASE, "OK");
                }
                else
                {
                    mmiSendJsonErrorCode(param->sock, -1-VUE_ERROR_BASE, "ERROR");
                }

                if(g_web_take_photo_cb.f_takePhotoUnlock) 
                {
                    g_web_take_photo_cb.f_takePhotoUnlock;
                }
            }
            else
            {
                mmiSendJsonErrorCode(param->sock, -1-VUE_ERROR_BASE, "ERROR");
            }
            break;
        }
        case WEB_BUTTON_TYPE_LOAD:
        {
            //webLoadProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_RELAYCONTRO:
        {
            cJSON * root = NULL;
            char relay[40] = {0};
            status_t status = OK;
            char action[40] = {0};
            char openMode[40] = {0};
            egsRelayOpenInfo_t openInfo;

            root = cJSON_Parse(param->data);
            if (root)
            {
                getItemValueFromObject("relay", relay, sizeof(relay), root);
                getItemValueFromObject("action", action, sizeof(action), root);
                getItemValueFromObject("openMode", openMode, sizeof(openMode), root);
            }
            memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
            openInfo.isAlways = atoi(openMode);
            openInfo.result = RELAY_OPEN_SUCCESS;
            openInfo.type = RELAY_OPEN_TYPE_WEB;
            openInfo.relayIndex = atoi(relay)-1;

            if (atoi(action) == 1)/*open*/
            {
                status = egsInformRelayOpen(&openInfo);
            }
            else
            {
                status = egsInformRelayClose(&openInfo);
            }

            if (OK == status)
            {
                mmiSendJsonErrorCode(param->sock, status-VUE_ERROR_BASE, "OK");
            }
            else
            {
                mmiSendJsonErrorCode(param->sock, status-VUE_ERROR_BASE, "ERROR");
            }
            cJSON_Delete(root);
        }
        default:
        {
            break;
        }
    }

    return OK;
}

status_t webProductHttpInit()
{
	//webModuleInitRegister(webModuleInit);
    mtAddHttpGetFunc(NULL, HTTP_GET_JSON_DATA_NAME, (FUNCPTR)mtHttpProductGetDataProcess, MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpPostSockFunc(NULL, (FUNCPTR)mtHttpProductPostDataProcess, HTTP_GET_JSON_DATA_NAME, MT_HTTP_POST_SYNC_SELF_RSP);
    return OK;
}
