/**
 * @file egsConfigApi.h
 * @brief EGS config模块头文件
 * @author Candy 2020-03-30
 */

#ifndef _EGS_CONFIG_API_H
#define _EGS_CONFIG_API_H

#include "coreBaseTypes.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_CARD_STR        "card"         /*卡*/
#define EGS_PWD_STR         "pwd"          /*密码*/
#define EGS_FACE_STR        "face"         /*人脸*/
#define EGS_QR_CODE_STR     "QRCode"       /*二维码*/
#define EGS_ID_CARD_STR     "IDCard"       /*身份证*/
#define EGS_TEMP_STR        "temp"         /*温度*/
#define EGS_HEALTH_CODE_STR "HealthCode"   /*健康码*/
#define EGS_MASK_STR        "mask"         /*口罩*/

#define EGS_FACE_N_STR        "face_n"         /*人脸不在库时通过，该条件只能与其他组合      */
#define EGS_TEMP_N_STR        "temp_n"         /*温度异常开门*/
#define EGS_HEALTH_CODE_N_STR "HealthCode_n"   /*健康码异常开门*/
#define EGS_MASK_N_STR        "mask_n"         /*口罩异常开门*/
#define EGS_ID_CARD_I_STR     "IDCard_i"       /*身份证号认证      ，IDCard缺省是做人脸匹配*/

#define EGS_HEALTH_CODE_SOURCE_UNKNOWN_STR       "unknown"
#define EGS_HEALTH_CODE_SOURCE_SHANGHAI_STR      "shanghai"
#define EGS_HEALTH_CODE_SOURCE_JIANGXI_STR       "jiangxi"
#define EGS_HEALTH_CODE_SOURCE_YUNNAN_STR        "yunnan"



#define EGS_RULE_NUMS_MAX     5


typedef enum 
{
    EGS_HEALTH_CODE_SOURCE_UNKUOWN = 0,
    EGS_HEALTH_CODE_SOURCE_SHANGHAI,
    EGS_HEALTH_CODE_SOURCE_JIANGXI,
    EGS_HEALTH_CODE_SOURCE_YUNNAN = 99,
    EGS_HEALTH_CODE_SOURCE_MAX
}egsHealthCodeSource_e;

/**
 * @brief egs config模块初始化接口
 * @return OK/ERROR
 */
status_t egsConfigInit();

/**
 * @brief egs config模块退出接口
 * @return OK/ERROR
 */
status_t egsConfigUnInit();

#ifdef __cplusplus
}
#endif

#endif

