/**
 * @file pfmRing.h
 * @brief ringTone 相关的接口
 * @author Candy 2016-05-24
 */
 
#ifndef _PFM_RING_H_
#define _PFM_RING_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif
#define PFM_RING_TYPE_SILENT    "None"
#define PFM_RING_TYPE_DEFAULT   "Default"
#define PFM_RING_PATH_LOCAL     "Local"
#define PFM_SYS_RING_PREFIX     "Type "

/**
 * @brief 检查联系人对应的铃声是否合法，如果合法就将铃声的全路径赋值给path
 * @param ringName 要检查的铃声，检查顺序为用户自定义目录，系统自带目录和dsp携带的铃声
 * @param 如果铃声合法，就保存铃声的全路径，便于UI进行铃声播放
 * @return OK/ERROR
 */
status_t pfmRingNameCheck(char *ringName, char *ringPath);

/**
 * @brief 从用户自定义文件中检查铃声是否合法，如果合法就将铃声的全路径赋值给path
 * @param ringName 要检查的铃声，检查顺序为用户自定义目录，系统自带目录和dsp携带的铃声
 * @param 如果铃声合法，就保存铃声的全路径，便于UI进行铃声播放
 * @return OK/ERROR
 */
status_t pfmCustomRingNameCheck(const char *ringName, char *ringPath);

/**
 * @brief 铃声名称匹配(不区分大小写)
 * @param standardRingName 自动生成的标准铃声名称, (ringKList)
 * @param cmpRingName 要比较的铃声名称
 * @return true/false
 */
bool_t pfmRingNameCaseCmp(char *standardRingName, char *cmpRingName);

/**
 * @brief 检查ringTone是否合法，这个函数只检查dsp的tone音
 * @param ringType 铃声标号
 * @param ringPath 保存铃声的路径，其实只要保存名字就可以，dsp可以自己识别
 * @return OK/ERROR
 */
status_t pfmRingToneCheck(int32_t ringType, char *ringPath);

/*
 * @brief 打印获取到的列表，调试用
 */
void pfmRingListShow();

/*
 * @brief 获取默认铃声类型的名字
 * @param buf 存储铃声名字的存储空间
 * @param size buf指向的空间大小
 * @return OK/ERROR;
 */
status_t pfmRingGetTypeDefaultName(char *buf, int32_t size);

/*
 * @brief 获取静音铃声类型的名字，即不需要播放铃声的铃声类型名字
 * @param buf 存储铃声名字的存储空间
 * @param size buf指向的空间大小
 * @return OK/ERROR;
 */
status_t pfmRingGetTypeSilentName(char *buf, int32_t size);

/*
 * @brief 检查铃声类型是否是静音类型，即不需要播放的铃声
 * @param ringName 铃声类型名字
 * @return TRUE/FALSE
 */
bool_t pfmRingTypeSilentCheck(const char *ringName);

/*
 * @brief 获取系统支持的铃声数量；受限于产品的flash资源
 * @return 铃声个数
 */
int32_t pfmRingGetAvailableRingNum();

/*
 * @brief 获取产品支持的铃声中(按照一定顺序排序后)指定index的铃声名字
 * @param index 铃声的索引，0~N
 * @param buf 存储铃声名字的存储空间
 * @param size buf的存储空间大小
 * @return OK/ERROR
 */
status_t pfmRingGetAvailableRingNameByIndex(int32_t index, char *buf, int32_t size);


/**
 * @brief 获取ring铃声名字列表
 * @param void
 * @return 返回一个ulist_t列表
 */
ulist_t * pfmRingListGet();

/*
 * @brief 获取铃声路径的个数
 */
int32_t pfmRingPathNumberGet();
/*
 * @brief 获取铃声路径的名字
 * @param index 第index个铃声路径
 * @param name 名字
 * @param len name的长度
 * @return OK/ERROR
 */
status_t pfmRingPathNameGet(int32_t index, char *name, int32_t len);

/*
 * @brief 获取铃声路径下铃声的个数
 * @param pathName 路径名称
 * @return 铃声个数
 */
int32_t pfmRingNameNumberGet(char *pathName);

/*
 * @brief 获取铃声路径下铃声的名字
 * @param pathName 路径名称
 * @param index 路径下，第index个铃声名字
 * @param name 名字
 * @param len name的长度
 * @return OK/ERROR
 */
status_t pfmRingNameGet(char *pathName, int32_t index, char *name, int32_t len);

/*
 * @brief 获取用户自定义铃声
 * @param ulist_t 用于存储获取到的铃声
 * @return OK/ERROR
 */
status_t pfmCustomRingFileListGet(ulist_t *ringList);

/*
 * @brief 获取指定sdevSubName下铃声
 * @param ringList 用于存储获取到的铃声
 * @param sdevSubName 
 * @return OK/ERROR
 */
status_t pfmCustomRingFileListGetBySdevSubName(ulist_t *ringList, char *sdevSubName);

/**
 * @brief PFM ringTone 模块初始化
 * @param 无
 * @return 无
 */
void pfmRingModuleInit();

/**
 * @brief PFM ringTone 模块取消初始化
 * @param 无
 * @return 无
 */
void pfmRingModuleUninit();

/**
 * @brief 获取指定文件夹里所有音频文件的真实路径
 * @param folder 文件夹名字
 * @param list 存放音频文件的list
 */
void pfmRingGetAllFilePathByFolder(const char *folder, ulist_t *list);



status_t pfmCustomRingRegister(const char *sdevSubName, const char *pathName, const char *fileName);
status_t pfmCustomRingUnregister(const char *sdevSubName, const char *fileName);

#ifdef __cplusplus
}
#endif

#endif

