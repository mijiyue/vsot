
#ifndef _VSOT_WEB_SERIAL_H_
#define _VSOT_WEB_SERIAL_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webEnableTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webEnableTypeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webBaudRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webBaudRateWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webIntervalWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webSerialUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webSerialUrlWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

/**
 * @brief 写入串口URL信息
 *
 * @param pEnv 环境指针
 * @param pObject 对象指针
 * @param pInputBuf 输入缓冲区指针
 * @param pArgs 参数指针
 * @return RLSTATUS 返回操作状态
 */
RLSTATUS webSerialUrlInfoWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

/**
 * @brief 读取串口协议信息
 *
 * @param pEnv 环境指针
 * @param pOutputBuf 输出缓冲区指针
 * @param pObject 对象指针
 * @param pArgs 参数指针
 */
void webSerialAgreementRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/**
 * @brief 读取串口IP信息
 *
 * @param pEnv 环境指针
 * @param pOutputBuf 输出缓冲区指针
 * @param pObject 对象指针
 * @param pArgs 参数指针
 */
void webSerialIpRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/**
 * @brief 读取串口端口信息
 *
 * @param pEnv 环境指针
 * @param pOutputBuf 输出缓冲区指针
 * @param pObject 对象指针
 * @param pArgs 参数指针
 */
void webSerialPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/**
 * @brief 读取串口HTTP信息
 *
 * @param pEnv 环境指针
 * @param pOutputBuf 输出缓冲区指针
 * @param pObject 对象指针
 * @param pArgs 参数指针
 */
void webSerialHttpInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif