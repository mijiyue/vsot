#ifndef HEADER_CERT_MANAGER
#define HEADER_CERT_MANAGER

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define CERT_CN_LEN_MAX     64  /* Common Name length */
#define CERT_O_LEN_MAX      64  /* Orgnization length */
#define CERT_TIME_LEN_MAX   32  /* Not Before or Not After length */

/**
 * @brief 支持证书管理的app列表
 */
typedef enum
{
    CERT_APP_HTTPS = 0,     /* local https web server */
    CERT_APP_SIPTLS,        /* sip tls */
    CERT_APP_OPENVPN,       /* openvpn */
    CERT_APP_DOT1X,         /* 802.1x */
}certAppType_e;

/**
 * @brief 证书有默认证书和用户自定义证书
 */
typedef enum
{
    CERT_USE_DEFAULT = 0,
    CERT_USE_CUSTOM,
}certUseType_e;

/**
 * @brief 获取系统中内置的和用户自定义的信任证书列表文件的全路径包括文件名(例如/tmp/permission.pem)
 * @param buf  用于保存信任证书列表完整路径的存储空间
 * @param size  buf的大小
 * @return OK/ERROR  OK:证书已生并存放到buf中的路径里; ERROR:证书产生失败，buf中为空
 */
status_t certMGetPermissionFileFullPath(char *buf, int32_t size);

/**
 * @brief 获取系统中内置的可用设备证书完整路径，优先使用客户自定义的设备证书，其次使用ca生成的设备证书
 * @param buf  用于保存设备证书列表完整路径的存储空间
 * @param size  buf的大小
 * @return OK/ERROR  OK:证书已生并存放到buf中的路径里; ERROR:证书不存在或者不合法，buf中为空
 */
status_t certMGetDefaultDeviceCertFullPath(char *buf, int32_t size);

/**
 * @brief 获取系统中正在使用的设备证书完整路径，根据配置决定使用内置的还是用户自定义的
 * @param buf  用于保存设备证书列表完整路径的存储空间
 * @param size  buf的大小
 * @return OK/ERROR  OK:证书已生并存放到buf中的路径里; ERROR:证书产生失败，buf中为空
 */
status_t certMGetDeviceCertFullPath(char *buf, int32_t size);

/**
 * @brief 获取系统指定应用的特殊证书存放完整路径包括文件名
 * @param application  要获取的证书所属app类型
 * @param useType  获取默认证书/用户自定义证书
 * @param fileName  获取的证书名字
 * @param buf  保存证书全路径的存储空间
 * @param size  buf的大小
 * @return OK/ERROR  OK:证书存在; ERROR:证书不存在
 */
status_t certMGetCertFileFullPath(certAppType_e application, certUseType_e useType, 
    char *fileName, char *buf, int32_t size);

/**
 * @brief 获取系统指定路径下制定文件的完整路径(包括文件名)
 * @param sdevName  要获取的证书路径(sdev name)
 * @param file  要获取的证书文件名, 全称/后缀(*.crt/ *.pem)/ *(任意类型文件, 存在多个时取第一个)
 * @param buf  保存证书全路径的存储空间
 * @param size  buf的大小
 * @return OK/ERROR  OK:证书存在; ERROR:证书不存在
 */
status_t certMGetFileFullPath(char *sdevName, char *file, char *buf, int32_t size);

/**
 * @brief 检查证书的合法性；目前只支持 DER/PEM 两种编码格式的证书
 * @param filePath 证书的完整路径. (例如/etc/ca.crt)
 * @return TRUE:合法  FALSE:不合法
 */
bool_t certMCheckCertValidation(const char *filePath);

/**
 * @brief 读取证书中的特定信息; 目前只支持: 证书所属者、证书签发者和有效期截止时间
 * @param filePath 证书的完整路径
 * @param issueTo 证书所有者信息存储空间首地址
 * @param toSize issueTo的大小(Bytes, 建议64Bytes)
 * @param issueBy 证书签发者信息存储空间首地址
 * @param bySize issueBy的大小(Bytes, 建议64Bytes)
 * @param expiration 证书有效期截止时间存储空间首地址
 * @param size expiration的大小(Bytes, 建议32Bytes)
 * @return TRUE:读取成功; FALSE:读取失败。
 */
bool_t certMGetCertInfo(const char *filePath, char *issueTo, int32_t toSize,
    char *issueBy, int32_t bySize, char *expiration, int32_t size);
    
/**
 * @brief certManager模块初始化
 * @param permissionFileFullPath  信任证书的完整路径，例如(/tmp/permission.pem)
 * @return 无
 */
void certManagerInit(const char *permissionFileFullPath);

/**
 * @brief certManager模块uninit接口，在平台需要重启或者卸载时执行
 * @param 无
 * @return 无
 */
void certManagerUninit();

#ifdef __cplusplus
}
#endif

#endif

