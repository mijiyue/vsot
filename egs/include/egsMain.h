/**
 * @file egsMain.h
 * @brief EGS 主处理模块头文件定义
 * @author Candy 2020-03-30
 */

#ifndef _EGS_MAIN_API_H
#define _EGS_MAIN_API_H

#include "coreBaseTypes.h"
#include "storageApi.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 *@brief web导出egslog的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query example: 若发起的activeURL为 http://172.16.0.10/cgi-bin/syslog?type=syslog
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int HttpGetAccessTableData(int32_t socket, const char *clientIp, char *query);


#ifdef __cplusplus
}
#endif

#endif

