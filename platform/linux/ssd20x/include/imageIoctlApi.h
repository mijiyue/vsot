#ifndef _IMAGE_IOCTL_API_H
#define _IMAGE_IOCTL_API_H

/*
* @file imageIoctlApi.h
* @brief 图片控制
*
* @author summer 2022-2-9
*/

/**
 *@brief 文件类型
 */
typedef enum
{
    IMAGE_FILE_TYPE_XML,        /*XML电话本*/
    IMAGE_FILE_TYPE_LDAP,       /*LDAP电话本*/
    IMAGE_FILE_TYPE_CALLLOG,    /*calllog*/
    IMAGE_FILE_TYPE_LOCAL,      /*本地电话本*/

    IMAGE_FILE_TYPE_MAX,
}imageType_e;

/**
 * @brief 获取联系人相关人像
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageId 人像唯一标识/文件名
 * @param imageData 存放人像数据指针
 * @return 人像数据流长度
 */
int32_t imageGetDataById(imageType_e imageType, char *imageId, void **imageData);

/**
 * @brief 保存人像数据
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageData 人像数据
 * @param imageLen 人像数据长度
 * @return 人像唯一标识(imageId),需要free
 */
char *imageSaveDataToFile(imageType_e imageType, void *imageData, int32_t imageLen);

/**
 * @brief 根据传入文件名及文件数据保存人像文件
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageData 人像数据
 * @param imageLen 人像数据长度
 * @param fileName 文件名，传null默认使用时间戳生成jpeg文件
 * @return 人像唯一标识(imageId),需要free
 */
char *imageSaveDataToFileByFileName(imageType_e imageType, void *imageData, int32_t imageLen, char *fileName);

/**
 * @brief 删除人像
 * @param imageType 头像所属类型：xml、ldap、calllog
 * @param imageId 人像唯一标识/文件名
 * @return OK/ERROR
 */
status_t imageDeleteById(imageType_e imageType, char *imageId);

#endif


