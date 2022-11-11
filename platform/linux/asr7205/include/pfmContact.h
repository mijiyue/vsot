/**
 *@file pfmContact.h
 *@brief contact通用API
 *@Author diablo
 *@date 2015-09-09
 *  All the contact information are stored in SQL. We divide that into three parts: contact, group,
 *  And contact_group which is the bridge of the contact and group .
 *  1.  Contact table define
 *      a)  SQL TABLE columns:
 *          Id, name,tel1,tel2,tel3, ringId
 *  2.  Group table define
 *      a)  SQL TABLE columns:
 *          Id, name
 *  3.  Contact_group table define
 *      a)  SQL TABLE columns:
 *          Id, gId, cId
 *      Denote: gId is the REFERENCES of group ID, cId is the REFERENCES of contact ID.
 *@update
 *      2015-11-16
 *          网络电话本当前实现了xml网络电话本部分。ldap部分还没有实现。接口先确定下来。
 *          接口基本通用。网络电话本需要先调用netPhoneBookOpen 打开，最后调用netPhoneBookClose关闭。调用其他接口时pb参数要传网络电话本的描述符，param参数传当前数据对应的url，网络电话本获取group信息时param参数传"groups"字符串。
 *          本地电话本的操作，直接调用contact的接口，pb和param都传NULL。
 *          详细使用可参考contactConsole.c文件
 */

#ifndef _PFM_CONTACT_H_
#define _PFM_CONTACT_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "pfmApi.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif


#define MAX_CONTACTS_ITEM_LEN  64          //(E164_LEN_MAX)  T8946修改长度到64 

#define DB_CONTACT_TABLE_NAME_STR SDEV_TAB_LOCAL_CONTACT_NAME
#define DB_GROUP_TABLE_NAME_STR SDEV_TAB_LOCAL_GROUP_NAME
#define DB_CONTACT_GROUP_TABLE_NAME_STR SDEV_TAB_LOCAL_GROUPCONTACT_NAME


#define MAX_SEARCH_RES_NUM 512
#define MAX_CONTACT_SEARCH_NUM 100

typedef enum
{
    CONTACT_SEARCH_INVALID,
    CONTACT_SEARCH_ALL,        /* search结果为所有的contact_id "select ID from contacts" */
    CONTACT_GROUP_SEARCH_BY_CONTACT_ID, /* select ID from contact_group where contact_id = 'str' */
    CONTACT_SEARCH_NUMBER,     /* 根据号码模糊查找联系人 select ID from contacts where tel1 like 'str' or tel2 like 'str' or tel3 like 'str'*/
    CONTACT_SEARCH_NUMBER_OR_NAME,	   /* 根据号码名字模糊查找联系人 select ID from contacts where tel1 like 'str' or tel2 like 'str' or tel3 like 'str' or name like 'str'*/
    CONTACT_SEARCH_NAME,       /* 根据name模糊查找联系人 select ID from contacts where name like 'str'*/
    CONTACT_SEARCH_RINGID,     /* 查找指定ringId的联系人 "select ID from contacts where ringId = 'str'" */
    CONTACT_SEARCH_GROUP_NAME, /* "select contact_id from contact_group where group_id in (select ID from group where name='str')" */
    CONTACT_SEARCH_GROUP_ID,   /* "select ID from contacts where ID IN (select contact_id from contact_group where group_id='str')" */
    CONTACT_SEARCH_CONTACT_ID_TO_GROUP_ID, /* "select group_id from contact_group where contact_id='str'"*/
    CONTACT_SEARCH_ALL_NEEDED,     /* "select ID,name,tel1,tel2,tel3,photoId,alias from contacts" */
    CONTACT_SEARCH_NUMBER_EQUAL,   /* "select * from contacts where tel1='str' or tel2='str' or tel3='str'" */
    CONTACT_SEARCH_BY_GROUP_NAME,  /* 根据分组名字查分组ID "select ID from groups where name='str'" */
    CONTACT_SEARCH_ALL_INFO,       /* "select ID,name,tel1,tel2,tel3,ringId,alias from contacts;" */
    CONTACT_SEARCH_ALLINFO,        /* "select * from contacts;" */
    CONTACT_SEARCH_GROUP_ALLINFO,  /* "select * from groups;" */
    CONTACT_SEARCH_CONTACT_GROUP_ALLINFO, /* "select * from contact_group" */
    CONTACT_SEARCH_REMOTEXML_INFO,        /* "select * from remoteXml where route='str';" */
    CONTACT_SEARCH_AVATAR,
}contactSearchType_e;

typedef enum
{
    CONTACT_SORT_INVALID,
    CONTACT_SORT_NAME_ASC,
    CONTACT_SORT_NAME_DESC,
    CONTACT_SORT_TEL1_ASC,
    CONTACT_SORT_TEL1_DESC,
    CONTACT_SORT_TEL2_ASC,
    CONTACT_SORT_TEL2_DESC,
    CONTACT_SORT_TEL3_ASC,
    CONTACT_SORT_TEL3_DESC,
    CONTACT_SORT_RINGID_ASC,
    CONTACT_SORT_RINGID_DESC
}contactSearchSort_e;

typedef enum
{
    CONTACT_ADD_SUCCESS = 0,
    CONTACT_ADD_ERROR = -1,
    CONTACT_EXISTING = -2,    /**< 添加联系人错误信息 已存在 */
    CONTACT_FULL = -3,        /**< 添加联系人错误信息 已满 */
    CONTACT_ADDGROUP_ERROR = -4,        /**< 添加联系人错误信息          添加组失败 */
}addContactResult_e;


typedef struct{
    contactSearchType_e curType; /**< 当前搜索联系人的类型，全局/号码/名称/别名 等 */
    contactSearchSort_e curSort; /**< 当前搜索联系人的排序类型, 按何类型升序降序？ */
    char filterStr[MAX_CONTACTS_ITEM_LEN]; /**< 当前搜索联系人的 */
}contactSearchInfo_t;

#define MAX_CONTACT_GROUP_NUM 10

//#define CONTACT_COLUMN_NUM 8
#define LOCAL_CONTACT_COLUMN_NUM 10
//#define XML_NET_CONTACT_COLUMN_NUM 7
//#define LDAP_CONTACT_COLUMN_NUM 8
#define REMOTE_XML_COLUMN_NUM 20    /* 远程电话本数据存储在本地数据库所用表格列数 */
#define REMOTE_XML_CUSTOM_COLUMN_NUM 6  /* 自定义属性表格数据列数 ID + xmlIndex + displayAttrs + CONTACT_CUSTOM_COLUMN_NUM */

#define CONTACT_CUSTOM_COLUMN_NUM 4     /* 受限于创建的表格列数，目前不能超过6 */

#define CONTACT_INT_ID "ID"
#define CONTACT_CHAR_NAME "name"
#define CONTACT_CHAR_TEL1 "tel1"
#define CONTACT_CHAR_TEL2 "tel2"
#define CONTACT_CHAR_TEL3 "tel3"
#define CONTACT_CHAR_RINGID "ringId"
#define CONTACT_INT_PHOTOID "photoId"
#define CONTACT_INT_LINE "line"
#define CONTACT_CHAR_ALIAS "alias"
#define CONTACT_CHAR_URL "url"
#define CONTACT_CHAR_MAIL "mail"
#define CONTACT_INT_ISAUTOPRO "isAutoPro"
#define CONTACT_CHAR_GROUPS "GROUPS"
#define CONTACT_INT_TEL1_LINE   "tel1Line"
#define CONTACT_INT_TEL2_LINE   "tel2Line"
#define CONTACT_INT_TEL3_LINE   "tel3Line"
#define CONTACT_CHAR_XML_INDEX  "xmlIndex"

#define CONTACT_CHAR_CUSTOM_NAME    "customXXX"
#define CONTACT_CHAR_DISPLAY_ATTRS  "displayAttrs"
/**
 *@brief 
 *  id 为数据库中的主键，不连续
 *  name 联系人名字
 *  alia 别名
 *  tel1 联系人电话
 *  tel2 联系人电话
 *  tel2 联系人电话
 *  mail 联系人邮箱，只有ldap电话本有，本地电话本和xml网络电话本此处为空字符串
 *  url ldap电话本和xml网络电话本有，本地电话本此处为空字符串
 *  ringId 铃声类型
 *  groupIdList 联系人所属组的结构体内部包含所属组的个数和保存groupId的动态数组
 */
typedef struct
{
    int32_t id; /*the id that specified in contact table*/
    char name[MAX_CONTACTS_ITEM_LEN];
    char alias[MAX_CONTACTS_ITEM_LEN];  /*别名，用于中文排序*/
    char tel1[MAX_CONTACTS_ITEM_LEN];
    char tel2[MAX_CONTACTS_ITEM_LEN];
    char tel3[MAX_CONTACTS_ITEM_LEN];
    int32_t tel1Line;
    int32_t tel2Line;
    int32_t tel3Line;
    char mail[MAX_CONTACTS_ITEM_LEN];
    char url[URL_LEN_MAX];
    char ringId[FILE_NAME_LEN_MAX]; /*the ring id defined in other module.*/
    int32_t photoId;
    int32_t line;
    tIdList groupIdList;
    int32_t isAutoPro;
    columnValue_t customColumn[CONTACT_CUSTOM_COLUMN_NUM];
    int32_t customColumnNums;
}contactInfo_t;


#define GROUP_COLUMN_NUM 3

#define GROUP_INT_ID "ID"
#define GROUP_CHAR_NAME "name"
#define GROUP_CHAR_RINGTYPE "ringType"

typedef struct
{
    int32_t id;
    char ringType[FILE_NAME_LEN_MAX];
    char name[MAX_CONTACTS_ITEM_LEN];
}groupInfo_t;

#define CONTACT_GROUP_COLUMN_NUM 3

#define CONTACT_GROUP_INT_ID "ID"
#define CONTACT_GROUP_INT_GROUPID "group_id"
#define CONTACT_GROUP_INT_CONTACTID "contact_id"

typedef struct
{
    int32_t id;
    int32_t contactId;
    int32_t groupId;
}contactGroupInfo_t;

typedef enum
{
    CONTACT_COLUMN_ID = 0,
    CONTACT_COLUMN_NAME,
    CONTACT_COLUMN_TEL1,
    CONTACT_COLUMN_TEL2,
    CONTACT_COLUMN_TEL3,
    CONTACT_COLUMN_RINGID,
    CONTACT_COLUMN_PHOTOID,
    CONTACT_COLUMN_LINE,
    CONTACT_COLUMN_ALIAS,
    CONTACT_COLUMN_ISAUTOPRO,
    CONTACT_COLUMN_MAX
}contactColumn_e;

typedef enum
{
    CONTACT_GROUP_COLUMN_ID = 0,
    CONTACT_GROUP_COLUMN_GROUPID,
    CONTACT_GROUP_COLUMN_CONTACTID
}contactGroupColumn_e;

typedef enum
{
    GROUP_COLUMN_ID = 0,
    GROUP_COLUMN_NAME,
    GROUP_COLUMN_RINGTYPE
}groupColumn_e;

/*Contact API*/

/*input utf-8, return the PY string*/ 
int32_t findPY(const unsigned char *input, char *py);

/**
 *@brief get the num of the contacts
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return 成功返回组总数，失败返回-1
 */
int32_t getContactNum(sDB *pb, const char *param);

/**
 *@brief 以contactId获取其所属组的groupId 未做排序
 *@param contactId 指定的contactId
 *@param idList 存储groupId的结构体的地址
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *return OK/ERROR
 */
status_t getGroupIdByContactId(int32_t contactId, tIdList *idList, sDB *pb, const char *param);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。按name排序
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息, 调用者负责free掉info->groupIdList.id
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getContactInfoByIndex(int32_t rowIndex, contactInfo_t *info, sDB *pb, const char *param);
/**
 *@brief get the contact info
 *@param id -  the id of contact we want to query
 *@param info – the info we will store. 调用者负责free掉info->groupIdList.id
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param - 本地电话本传NULL。查看网络电话本，传url。查看ldap电话本，待定。
 *@return OK/ERROR
 */
status_t getContactInfo(int32_t id, contactInfo_t *info, sDB *pb, const char *param);
/**
 *@brief update the contact info into contact table.
 *@param info – the content of the contact, it should include the correct contact id.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
addContactResult_e setContactInfo(contactInfo_t *info, sDB *pb, const char *param);

/**
 * @brief 将联系人添加到分组，一个联系人可以对应多个分组
 * @param contactId 要添加到分组的联系人Id
 * @param groupIdList 联系人添加到分组的分组列表
 * @return addContactResult_e
 */
addContactResult_e addContactGroupInfo(int32_t contactId, tIdList* groupIdList);

/**
 * @brief 更改联系人的分组
 * @param contactId 要更改分组的联系人Id
 * @param groupIdList 联系人新分组的ID列表
 * @return addContactResult_e
 */
addContactResult_e setContactGroupInfo(int32_t contactId, tIdList *groupIdList);

/**
 *@brief delete the specified contact.
 *@param id – the contact id in contact table.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t delContact(int32_t id, sDB *pb, const char *param);
/**
 *@brief delete all the contact in table.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t delAllContact(sDB *pb, const char *param);

/**
 * @brief 删除通过自动升级方式添加的联系人
 * @return OK/ERROR
 */
status_t delAutoProvisionContact();


/**
 *@brief add a contact to contact table.
 *@param info – the contact info. Note: the id in info should be zero. If contact added successful, the id should be write into info.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
addContactResult_e addContact(contactInfo_t *info, sDB *pb, const char *param);

/* 增加数据用事务操作 */
status_t pfmBeginTransaction(sDB *pb);

/* 结束事务 */
status_t pfmEndTransaction(sDB *pb);


/* Group API */
/**
 *@brief get the num of all the groups
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return 成功返回组总数，失败返回-1
 */
int32_t getGroupNum(sDB *pb, const char *param);
/**
 *@brief add a new group into group table.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return OK/ERROR
 */
addContactResult_e addGroup(groupInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 设置联系人分组信息
 *@param id 要更新的联系人分组ID
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return OK/ERROR
 */
addContactResult_e setGroupInfo(int32_t groupId, groupInfo_t *info, sDB *pb, const char *param);

/**
 *@brief get the group info by groupId.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getGroupInfo(int32_t groupId, groupInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。按组名name做了排序
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getGroupInfoByIndex(int32_t rowIndex, groupInfo_t *info, sDB *pb, const char *param);

#if 0 /*与getGroupMem接口重复*/
/**
 *@brief get the members num of the specified group.
 *@param gIdx – group groupId
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return 成功返回本组中contact的数量，失败返回-1
 */
int32_t getGroupMemNum(int32_t groupId, sDB *pb, const char *param);
#endif

/**
 *@brief 本地电话本通过groupId获取联系人分组所对应的联系人信息,按name排序
 *@如果只是想获取数目，idList 传NULL即可
 *@param groupId – group index
 *@param idList – 包含在此组的contact id.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return 返回Id的数目
 */
int32_t getGroupMem(int32_t groupId, tIdList *idList, sDB *pb, const char *param);

#if 0 /*与getGroupMem接口重复*/
/**
 * @brief 本地电话本通过groupId获取联系人分组所对应的联系人信息,按name排序
 * @param groupId
 * @param idList 存储获取到的联系人ID，需要调用者free ID
 * @return OK/ERROR
 */
status_t getContactByGroupId(int32_t groupId, tIdList *idList);
#endif

/**
 *@brief delete the group by id.
 *@param id 指定组的id
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return OK/ERROR
 */
status_t delGroup(int32_t id, sDB *pb, const char *param);
/**
 *@brief delete all the groups
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return OK/ERROR
 */
status_t delAllGroup(sDB *pb, const char *param);

/**
 *@brief 搜索电话本内容 info中可以设置排序方法
 *@param info 设置搜索信息
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *return 成功返回结果，需要用contactFreeResult函数释放内存。失败返回NULL
 */
pfmSearchResult_t *contactSearch(contactSearchInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 分页搜索电话本内容, info中可以设置排序方法
 *@param info 设置搜索信息
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@param page 从第几页开始返回结果, 从1开始
 *@param pagecount 表示的是一页的最大个数.小于等于0查全部联系人
 *return 成功返回结果，需要用pfmFreeSearchResult函数释放内存。失败返回NULL
 */
pfmSearchResult_t *contactSearchByPage(contactSearchInfo_t *info, sDB *pb, const char *param, int32_t page, int32_t pagecount);

/**
 *@brief get the num of all the contact_group
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"groups"，本地电话本传NULL
 *@return 成功返回组总数，失败返回-1
 */
int32_t getContactGroupNum(sDB *pb, const char *param);

/**
 *@brief get the contact_group info by id.
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传"contact_group"，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getContactGroupInfo(int32_t id, contactGroupInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。未做排序
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getContactGroupInfoByIndex(int32_t rowIndex, contactGroupInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 通过号码获取contact信息
 *@param tel 通过此电话号码获得信息
 *@param info 存储联系人信息的结构体指针 调用者负责free掉info->groupIdList.id
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return OK/ERROR
 */
status_t getContactInfoByTelNumber(const char *tel, contactInfo_t *info, sDB *pb, const char *param);

/**
 *@brief 通过号码从本地电话本中获取contact name 和 contact Id
 *@param telNumber 号码，查询条件
 *@param line 线路（本地电话本暂时没有区分，保留）
 *@param name 回填contact name。
 *@param nameLen name的最大长度
 *@param contactId 回填 contact Id。
 *@param ringType 回填铃声类型
 *@param ringLen 铃声长度
 *@return OK/ERROR
 */
status_t getLocalContactInfoByTelNumber(char *telNumber, int32_t line, char *name, int32_t nameLen, int32_t *contactId, char *ringType, int32_t ringLen);

/**
 *@brief 查询联系人的回调函数类型
 *@param name 查到的联系人name
 *@param funcParam 调用getLdapContactInfoByTelNumber函数时传递的参数funcParam会在此回调函数传回
 *@param type 联系人类型 0->LOCAL, 1->LDAP, 2->DSSKEY
 */
typedef int32_t (*noticeContactInfoFuncPtr)(char *name, int32_t funcParam);
/**
 *@brief 通过号码和线路异步查询ldap联系人，查到调用回调函数
 *@param telNumber 号码
 *@param line 线路
 *@param isIncoming  表示来电查询还是去电查询
 *@param noticeContactInfo 回调函数 noticeContactInfo(name)
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t getLdapContactInfoByTelNumber(char *telNumber, int32_t line, bool_t isIncoming, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);
/**
 *@brief 通过号码和线路异步查询XML网络电话本联系人，查到调用回调函数
 *@param telNumber 号码
 *@param line 线路
 *@param noticeContactInfo 回调函数 noticeContactInfo(name)
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t getXmlContactInfoByTelNumber(char *telNumber, int32_t line, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);

/**
 *@brief 通过号码和线路异步查询Broadsoft网络电话本联系人，查到调用回调函数
 *@param telNumber 号码
 *@param line 线路
 *@param noticeContactInfo 回调函数
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t getBwContactInfoByTelNumber(char *telNumber, int32_t line, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);

/**
 *@brief 通过号码从dsskey中获取name
 *@param telNumber 号码，查询条件
 *@param line 线路
 *@param name 回填name
 *@param nameLen name的最大长度
 *@param chan 通话的chan
 *@return OK/ERROR
 */
status_t getDsskeyContactNameByTelNumber(char *telNumber, int32_t line, char *name, int32_t nameLen, int32_t chan);

/**
 *@brief 通过号码和线路remote电话本联系人，查到调用回调函数
 *@param telNumber 号码
 *@param line 线路
 *@param noticeContactInfo 回调函数
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t getRemoteContactInfoByTelNumber(char *telNumber, int32_t line, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);

/**
 *@brief 通过号码和线路异步查询Bluetooth电话本联系人，查到调用回调函数
 *@param telNumber 号码
 *@param line 线路
 *@param noticeContactInfo 回调函数 noticeContactInfo(name)
 *@param funcParam 回调函数会传回此参数
 *@return OK/ERROR
 */
status_t getBluetoothContactInfoByTelNumber(char *telNumber, int32_t line, FUNCPTR noticeContactInfo, int32_t funcParam, int32_t source);

/**
 *@brief 打开网络电话本
 *@param 网络电话本名，只能是已定义好的XML_NET_PHONEBOOK_NAMEn, LDAP_NET_PHONEBOOK_NAMEn
 *@return 成功返回描述符，失败返回NULL
 */
sDB *netPhoneBookOpen(const char *name);
/**
 *@brief 关闭网络电话本
 *@param pb 网络phoneBook描述符
 *@return OK/ERROR
 */
status_t netPhoneBookClose(sDB *pb);

#define NET_PBOOK_GET_UPURL "netPhoneBookGetUpUrl"
#define NET_PBOOK_GET_TOPURL "netPhoneBookGetTopUrl"
/**
 *@brief 获取当前网络电话本数据对应url的上一层url
 *@param pb 网络phoneBook描述符
 *@param top 是否获取顶层url, TRUE获取顶层URL，FALSE获取上层URL
 *@return url，失败返回NULL。需要调用者ufree掉url释放内存
 */
char *getNetPhoneBookUpUrl(sDB *pb, bool_t top);

bool_t isNumberInContact(const char *number);

bool_t isContactExistence(contactInfo_t *info, sDB *pb, const char *param);

bool_t isContactExistenceInGroup(int32_t groupId,int32_t id, sDB *pb, const char *param);

status_t delContactGroupByContactId(int32_t contactId, sDB *pb, const char *param);
/**
 *@brief 系统启动时初始化数据表
 *@return OK/ERROR
 */
status_t createContactModuleDbTable();

/**
 *@brief 从contactSearch的查询结果searchResult中获取第rowIndex行contact的数据，0 < rowIndex
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param searchResult contactSearch的查询结果
 *@return OK/ERROR
 */
status_t getContactInfoFromSearchResult(int32_t rowIndex, contactInfo_t *info, pfmSearchResult_t *searchResult);

/**
 *@brief 从contactSearch的查询结果searchResult中获取第rowIndex行group的数据，0 < rowIndex
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param searchResult contactSearch的查询结果
 *@return OK/ERROR
 */
status_t getGroupInfoFromSearchResult(int32_t rowIndex, groupInfo_t *info, pfmSearchResult_t *searchResult);

/**
 *@brief 从contactSearch的查询结果searchResult中获取第rowIndex行contact_group的数据，0 < rowIndex
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param searchResult contactSearch的查询结果
 *@return OK/ERROR
 */
status_t getContactGroupInfoFromSearchResult(int32_t rowIndex, contactGroupInfo_t *info, pfmSearchResult_t *searchResult);

/**
 *@brief pfm周期更新远程数据库信息到本地，当周期配置改变时需要动态刷新一下计时器
 *@param seconds 新的刷新周期，单位:秒
 *@return 无
 */
void pfmRemoteDbUpdateTimerRefresh(int32_t seconds);

void pfmRemoteDbUpdateTimerStop(void);
/*
 *@brief获取自定义属性列表
 *@return 自定义属性列表
 */
ulist_t *pfmContactDisplayAttrListGet();

/**
 *@brief 获取本地电话本的最近联系人
 *@param total 获取数量
 *return 查询结果的id list
 */
ulist_t *pfmGetRecentLocalContacts(int32_t total);

/**
 *@brief 释放pfmGetRecentLocalContacts返回的list
 *@param 联系人Id list
 */
void pfmFreeContactIdList(ulist_t *contactIdList);

/**
 *@brief 通过号码获得华为电话本头像信息
 *@param tel 通过此电话号码获得信息
 *@param info 存储联系人信息的结构体指针 调用者负责free掉info->groupIdList.id
 *@param pb 网络phoneBook描述符，本地电话本传NULL
 *@param param 网络phoneBook传url，本地电话本传NULL
 *@return 成功返回结果，需要用pfmFreeSearchResult函数释放内存。失败返回NULL
 */
pfmSearchResult_t *getContactAvatarByTelNumber(const char *tel, sDB *pb, const char *param);

status_t pfmContactModuleInit();

status_t pfmContactModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif /* _CONTACT_H_ */
