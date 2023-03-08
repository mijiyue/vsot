/**
 * @file ncInstanceApi.h
 *
 * @brief NC实例化应用的控制接口声明
 *
 * @author songjupo  2016-7-7
 */

#ifndef NC_INSTANCE_API_H
#define NC_INSTANCE_API_H


#ifdef __cplusplus
extern "C" {
#endif

void ncInstanceInit();

void ncInstanceUninit();

void infoNcRegister(char *name, FUNCPTR infoElementValueGet);

#ifdef __cplusplus
}
#endif


#endif
 