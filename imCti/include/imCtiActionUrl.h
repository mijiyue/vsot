/**
 * @file  imCtiActionUrl.h
 * @brief imCti action url提供的API
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_ACTIONURL_H_
#define _IMCTI_ACTIONURL_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    VSOT_ACTION_URL_NONE = -1,
    VSOT_ACTION_URL_INPUT1 = 0,
    VSOT_ACTION_URL_INPUT2,
    VSOT_ACTION_URL_INPUT3,
    VSOT_ACTION_URL_RST_INPUT1,
    VSOT_ACTION_URL_RST_INPUT2,
    VSOT_ACTION_URL_RST_INPUT3,
    VSOT_ACTION_URL_OUTPUT1,
    VSOT_ACTION_URL_OUTPUT2,
    VSOT_ACTION_URL_RST_OUTPUT1,
    VSOT_ACTION_URL_RST_OUTPUT2,
    VSOT_ACTION_URL_TAMPER,
    VSOT_ACTION_URL_RST_TAMPER,
    VSOT_ACTION_URL_SENSOR1,
    VSOT_ACTION_URL_SENSOR2,
    VSOT_ACTION_URL_MAX,
    
}imCtiActionUrlType_e;

typedef enum
{
    ACTION_URL_INPUT_1 = 1,
    ACTION_URL_INPUT_2 = 2,
    ACTION_URL_INPUT_3 = 3,
}imCtiInputId_e;

typedef enum
{
    ACTION_URL_OUTPUT_1 = 1,
    ACTION_URL_OUTPUT_2 = 2,
        
}imCtiOutputId_e;

typedef enum
{
    ACTION_URL_DOORSENSOR_1 = 1,
    ACTION_URL_DOORSENSOR_2 = 2,
        
}imCtiDoorsensorId_e;

/*
* @brief 负责将action 事件发送给cti线程
* @param type action url的类型
* @return 无
*/
void imCtiActionUrlMsgSendByType(imCtiActionUrlType_e type, int32_t outputMode);

#ifdef __cplusplus
}
#endif

#endif

