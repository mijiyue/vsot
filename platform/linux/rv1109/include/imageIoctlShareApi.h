#ifndef _IMAGE_IOCTL_SHARE_API_H_
#define _IMAGE_IOCTL_SHARE_API_H_

#include "coreBaseTypes.h"

/**
 *@brief 头像文件类型(与注册的头像类型不同是为了保证可以直接单独使用imageIoctl模块而不依赖shareApi模块)
 */
typedef enum
{
    SHARE_API_IMAGE_TYPE_XML,        /*XML电话本*/
    SHARE_API_IMAGE_TYPE_LDAP,       /*LDAP电话本*/
    SHARE_API_IMAGE_TYPE_CALLLOG,    /*calllog*/
    SHARE_API_IMAGE_TYPE_LOCAL,      /*本地电话本*/

    SHARE_API_IMAGE_TYPE_MAX,
}saApiImageType_e;

typedef int32_t (*saImageGetDataByIdFunc)(saApiImageType_e imageType, char *imageId, void **imageData);
typedef char *(*saImageSaveDataToFileFunc)(saApiImageType_e imageType, void *imageData, int32_t imageLen);
typedef char *(*saImageSaveDataToFileByFileNameFunc)(saApiImageType_e imageType, void *imageData, int32_t imageLen, char *fileName);
typedef status_t (*saImageDeleteByIdFunc)(saApiImageType_e imageType, char *imageId);

/* 提供给外部模块注册头像相关函数的注册接口 */
void saRegisterImageGetDataByIdFunc(saImageGetDataByIdFunc func);
void saRegisterImageSaveDataFunc(saImageSaveDataToFileFunc func);
void saRegisterimageSaveDataToFileByFileNameFunc(saImageSaveDataToFileByFileNameFunc func);
void saRegisterImageDeleteByIdFunc(saImageDeleteByIdFunc func);

/**
 * @brief 获取联系人相关人像
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageId 人像唯一标识/文件名
 * @param imageData 存放人像数据指针
 * @return 人像数据流长度
 */
int32_t saImageGetDataById(saApiImageType_e imageType, char *imageId, void **imageData);

/**
 * @brief 保存人像数据
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageData 人像数据
 * @param imageLen 人像数据长度
 * @return 人像唯一标识(imageId),需要free
 */
char *saImageSaveDataToFile(saApiImageType_e imageType, void *imageData, int32_t imageLen);

/**
 * @brief 根据传入文件名及文件数据保存人像文件
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageData 人像数据
 * @param imageLen 人像数据长度
 * @param fileName 文件名，传null默认使用时间戳生成jpeg文件
 * @return 人像唯一标识(imageId),需要free
*/
char *saImageSaveDataToFileByFileName(saApiImageType_e imageType, void *imageData, int32_t imageLen, char *fileName);

/**
 * @brief 删除人像
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageId 人像唯一标识/文件名
 * @return OK/ERROR
 */
status_t saImageDeleteById(saApiImageType_e imageType, char *imageId);

#endif /*_IMAGE_IOCTL_SHARE_API_H_*/