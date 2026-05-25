#include "fcmsGroupCall.h"
#include "fcmsPnpDb.h"
#include "fcmsPnpMain.h"
#include "logApi.h"
#include "pfmContact.h"
#include "uEvent.h"
#include "ulist.h"
#include "uString.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FCMS_GROUP_CALL_MQTT_ACTION_SET 0
#define FCMS_GROUP_CALL_MQTT_ACTION_DEL 1
/** MQTT 规则块头节点的 deviceType 固定为房间类型。 */
#define FCMS_GROUP_CALL_MQTT_HEADER_DEVICE_TYPE_ROOM FCMS_GROUP_CALL_TYPE_ROOM

STATIC status_t fcmsGroupCallDbInfoGet(char *rule, char *parentRule, int32_t source, fcmsGroupCallEntry_t *info);
STATIC status_t fcmsGroupCallCloudRoomOldParentGet(const char *roomName, char *parentOut, size_t parentOutSz);
STATIC int32_t fcmsGroupCallCloudChildContactIdGet(const char *parentRule, const char *memberRule);
STATIC int32_t fcmsGroupCallCloudRoomCountWithParentRule(const char *belongGroup);
STATIC void fcmsGroupCallBuildingCloudRemoveIfUnused(const char *belongGroup);
STATIC void fcmsGroupCallMqttRuleCloudDeleteSubtree(const char *roomName, const char *childParentKey);
STATIC void fcmsGroupCallBuildingCloudEnsure(const char *belongGroup, const char *buildingName);
STATIC void fcmsGroupCallContactInfoGroupListFree(contactInfo_t *cinfo);
STATIC const char *fcmsGroupCallRuleContactDeviceContactNumberGet(pnpMqttGroupCallRuleContact_t *row,
                                                                  pnpMqttCallMode_e callMode);
STATIC const char *fcmsGroupCallEntryDeviceContactNumberGet(fcmsGroupCallEntry_t *info,
                                                            pnpMqttCallMode_e callMode);
STATIC status_t fcmsGroupCallMemberContactGetById(int32_t contactId, contactInfo_t *cinfo);
STATIC int32_t fcmsGroupCallMemberContactIdGetByTel(const char *tel);
STATIC int32_t fcmsGroupCallMemberContactUpdateById(int32_t contactId, const char *name, const char *tel,
                                                    int32_t sipLine);
STATIC int32_t fcmsGroupCallMemberContactUpsertByNameAndNumber(const char *name, const char *tel,
                                                               int32_t sipLine, int32_t preferredContactId);
STATIC int32_t fcmsGroupCallMemberContactUpsert(pnpMqttGroupCallRuleContact_t *row,
                                                int32_t preferredContactId);
STATIC int32_t fcmsGroupCallMemberContactUpsertByDbInfo(fcmsGroupCallEntry_t *dbInfo,
                                                        pnpMqttCallMode_e callMode);
STATIC void fcmsGroupCallMemberContactDelByTel(const char *tel);
STATIC void fcmsGroupCallMemberContactDelByDbInfo(fcmsGroupCallEntry_t *dbInfo);
STATIC status_t fcmsGroupCallMemberContactSyncOne(fcmsGroupCallEntry_t *dbInfo,
                                                  pnpMqttCallMode_e callMode);
STATIC bool_t fcmsGroupCallRuleMqttMemberChildEntryTypeOk(int32_t deviceType);
STATIC bool_t fcmsGroupCallBlockContainsMemberNumber(pnpMqttGroupCallRuleBlock_t *block, const char *number);
STATIC void fcmsGroupCallRemovedMemberContactsDelBeforeSubtree(pnpMqttGroupCallRuleBlock_t *block,
                                                               pnpMqttGroupCallRuleContact_t *header);
STATIC void fcmsGroupCallBlockMemberContactsDel(pnpMqttGroupCallRuleBlock_t *block);
STATIC void fcmsGroupCallRuleBlockApplySet(pnpMqttGroupCallRuleBlock_t *block);
STATIC void fcmsGroupCallRuleBlockApplyDel(pnpMqttGroupCallRuleBlock_t *block);

/* 在 DB 全表中按 rule、parentRule、source 查找一条群组呼叫记录 */
STATIC status_t fcmsGroupCallDbInfoGet(char *rule, char *parentRule, int32_t source, fcmsGroupCallEntry_t *info)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    fcmsGroupCallEntry_t infoTemp = {0};
    char *parentRuleValue = NULL;

    if (NULL == rule || NULL == info)
    {
        return ERROR;
    }

    parentRuleValue = (NULL == parentRule) ? "" : parentRule;
    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = 0; i < dbSize; i++)
    {
        memset(&infoTemp, 0, sizeof(infoTemp));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &infoTemp))
        {
            continue;
        }

        if (infoTemp.source == source && 0 == strcmp(infoTemp.rule, rule)
            && 0 == strcmp(infoTemp.parentRule, parentRuleValue))
        {
            *info = infoTemp;
            return OK;
        }
    }

    return ERROR;
}

/* 查询云端房间当前 DB 中的 parentRule，供 MQTT 更新时比对旧楼栋 */
STATIC status_t fcmsGroupCallCloudRoomOldParentGet(const char *roomName, char *parentOut, size_t parentOutSz)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    fcmsGroupCallEntry_t dbInfo = {0};

    if (NULL == roomName || '\0' == roomName[0] || NULL == parentOut || 0 == parentOutSz)
    {
        return ERROR;
    }

    parentOut[0] = '\0';
    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = 0; i < dbSize; i++)
    {
        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &dbInfo))
        {
            continue;
        }
        if (dbInfo.source != FCMS_PNP_SOURCE_CLOUD)
        {
            continue;
        }
        if (FCMS_GROUP_CALL_TYPE_ROOM != dbInfo.type)
        {
            continue;
        }
        if (0 == strcmp(dbInfo.name, roomName))
        {
            uStrSafeCopy(parentOut, (int32_t)parentOutSz, dbInfo.parentRule);
            return OK;
        }
    }

    return ERROR;
}

/* MQTT SET 重建子树前，按房间键与成员稳定键读取旧云端成员 contectId，供复用本地联系人。 */
STATIC int32_t fcmsGroupCallCloudChildContactIdGet(const char *parentRule, const char *memberRule)
{
    fcmsGroupCallEntry_t dbInfo = {0};

    if (NULL == parentRule || '\0' == parentRule[0] || NULL == memberRule || '\0' == memberRule[0])
    {
        return 0;
    }

    if (OK != fcmsGroupCallDbInfoGet((char *)memberRule, (char *)parentRule, FCMS_PNP_SOURCE_CLOUD, &dbInfo))
    {
        return 0;
    }
    if (FALSE == fcmsGroupCallDbInfoIsChildType(&dbInfo))
    {
        return 0;
    }

    return dbInfo.contectId;
}

/* 统计 parentRule 等于指定楼栋的云端房间条数 */
STATIC int32_t fcmsGroupCallCloudRoomCountWithParentRule(const char *belongGroup)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    int32_t cnt = 0;
    fcmsGroupCallEntry_t dbInfo = {0};

    /* 无效楼栋键：无法按 parentRule 匹配，匹配条数为 0（非 FCMS_GROUP_CALL_CMP_EQ 比较语义） */
    if (NULL == belongGroup || '\0' == belongGroup[0])
    {
        return 0;
    }

    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = 0; i < dbSize; i++)
    {
        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &dbInfo))
        {
            continue;
        }
        if (dbInfo.source != FCMS_PNP_SOURCE_CLOUD)
        {
            continue;
        }
        if (FCMS_GROUP_CALL_TYPE_ROOM != dbInfo.type)
        {
            continue;
        }
        if (0 == strcmp(dbInfo.parentRule, belongGroup))
        {
            cnt++;
        }
    }

    return cnt;
}

/* 若无子房间再挂该楼栋，则删除云端楼栋占位行 */
STATIC void fcmsGroupCallBuildingCloudRemoveIfUnused(const char *belongGroup)
{
    fcmsGroupCallEntry_t info = {0};

    if (NULL == belongGroup || '\0' == belongGroup[0])
    {
        return;
    }

    if (0 < fcmsGroupCallCloudRoomCountWithParentRule(belongGroup))
    {
        return;
    }

    if (OK != fcmsGroupCallDbInfoGet((char *)belongGroup, "", FCMS_PNP_SOURCE_CLOUD, &info))
    {
        return;
    }
    if (FCMS_GROUP_CALL_TYPE_BUILDING != info.type)
    {
        return;
    }

    (void)fcmsGroupCallDbInfoDelById(info.id);
}

/* 删除云端指定房间名及其下挂子项（parentRule 匹配 childParentKey） */
STATIC void fcmsGroupCallMqttRuleCloudDeleteSubtree(const char *roomName, const char *childParentKey)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    fcmsGroupCallEntry_t dbInfo = {0};

    if (NULL == roomName || '\0' == roomName[0])
    {
        return;
    }

    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = dbSize - 1; i >= 0; i--)
    {
        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &dbInfo))
        {
            continue;
        }
        if (dbInfo.source != FCMS_PNP_SOURCE_CLOUD)
        {
            continue;
        }

        if (FCMS_GROUP_CALL_TYPE_ROOM == dbInfo.type && 0 == strcmp(dbInfo.name, roomName))
        {
            (void)fcmsGroupCallDbInfoDelById(dbInfo.id);
            continue;
        }

        if (NULL != childParentKey && '\0' != childParentKey[0]
            && TRUE == fcmsGroupCallDbInfoIsChildType(&dbInfo)
            && 0 == strcmp(dbInfo.parentRule, childParentKey))
        {
            (void)fcmsGroupCallDbInfoDelById(dbInfo.id);
        }
    }
}

/* 确保云端存在对应楼栋（BUILDING）记录，供房间挂 parentRule；belongGroup 为 rule 键，buildingName 为展示名 */
STATIC void fcmsGroupCallBuildingCloudEnsure(const char *belongGroup, const char *buildingName)
{
    fcmsGroupCallEntry_t info = {0};
    const char *displayName = NULL;

    if (NULL == belongGroup || '\0' == belongGroup[0])
    {
        return;
    }

    if (OK == fcmsGroupCallDbInfoGet((char *)belongGroup, "", FCMS_PNP_SOURCE_CLOUD, &info))
    {
        if (FCMS_GROUP_CALL_TYPE_BUILDING == info.type)
        {
            return;
        }
        logWarn(gFcmsGroupCallLog, "%s: rule[%s] exists as non-building type=%d", __FUNCTION__, belongGroup,
                (int)info.type);
        return;
    }

    displayName = belongGroup;
    if (NULL != buildingName && '\0' != buildingName[0])
    {
        displayName = buildingName;
    }

    memset(&info, 0, sizeof(info));
    uStrSafeCopy(info.name, (int32_t)sizeof(info.name), displayName);
    uStrSafeCopy(info.rule, (int32_t)sizeof(info.rule), belongGroup);
    fcmsGroupCallAliasBuildByName(displayName, info.alias, (int32_t)sizeof(info.alias));
    info.parentRule[0] = '\0';
    info.type = FCMS_GROUP_CALL_TYPE_BUILDING;
    info.source = FCMS_PNP_SOURCE_CLOUD;
    info.sipLine = FCMS_GROUP_CALL_SIP_LINE_AUTO;
    if (OK != fcmsGroupCallDbInfoAdd(&info))
    {
        logError(gFcmsGroupCallLog, "%s: add building rule[%s] failed.", __FUNCTION__, belongGroup);
    }
}

/* 释放 getContactInfo 返回的 groupIdList 堆内存 */
STATIC void fcmsGroupCallContactInfoGroupListFree(contactInfo_t *cinfo)
{
    if (NULL == cinfo || NULL == cinfo->groupIdList.id)
    {
        return;
    }

    free(cinfo->groupIdList.id);
    cinfo->groupIdList.id = NULL;
    cinfo->groupIdList.num = 0;
}

/* MQTT 成员写设备联系人号码时，按当前呼叫模式选择 sipNumber 或 ip。 */
STATIC const char *fcmsGroupCallRuleContactDeviceContactNumberGet(pnpMqttGroupCallRuleContact_t *row,
                                                                  pnpMqttCallMode_e callMode)
{
    if (NULL == row)
    {
        return NULL;
    }

    if (PNP_MQTT_CALL_MODE_CLOUD == callMode)
    {
        if ('\0' != row->sipNumber[0])
        {
            return row->sipNumber;
        }
        if ('\0' != row->ip[0])
        {
            return row->ip;
        }
    }
    else
    {
        if ('\0' != row->ip[0])
        {
            return row->ip;
        }
        if ('\0' != row->sipNumber[0])
        {
            return row->sipNumber;
        }
    }

    return row->number;
}

/* DB 云端成员写设备联系人号码时，按当前呼叫模式选择 sipNumber 或 ip。 */
STATIC const char *fcmsGroupCallEntryDeviceContactNumberGet(fcmsGroupCallEntry_t *info,
                                                            pnpMqttCallMode_e callMode)
{
    if (NULL == info)
    {
        return NULL;
    }

    if (PNP_MQTT_CALL_MODE_CLOUD == callMode)
    {
        if ('\0' != info->sipNumber[0])
        {
            return info->sipNumber;
        }
        if ('\0' != info->ip[0])
        {
            return info->ip;
        }
    }
    else
    {
        if ('\0' != info->ip[0])
        {
            return info->ip;
        }
        if ('\0' != info->sipNumber[0])
        {
            return info->sipNumber;
        }
    }

    return info->rule;
}

/* 按联系人 id 扫描系统通讯录并回填整条联系人信息。 */
STATIC status_t fcmsGroupCallMemberContactGetById(int32_t contactId, contactInfo_t *cinfo)
{
    int32_t contactNum = 0;
    int32_t i = 0;

    if (contactId <= 0 || NULL == cinfo)
    {
        return ERROR;
    }

    contactNum = getContactNum(NULL, NULL);
    if (contactNum <= 0)
    {
        return ERROR;
    }

    for (i = 0; i < contactNum; i++)
    {
        memset(cinfo, 0, sizeof(*cinfo));
        if (OK != getContactInfoByIndex(i, cinfo, NULL, NULL))
        {
            fcmsGroupCallContactInfoGroupListFree(cinfo);
            continue;
        }
        if (contactId == cinfo->id)
        {
            return OK;
        }
        fcmsGroupCallContactInfoGroupListFree(cinfo);
    }

    return ERROR;
}

/* 通过号码读取系统通讯录 id；失败返回 0。 */
STATIC int32_t fcmsGroupCallMemberContactIdGetByTel(const char *tel)
{
    contactInfo_t cinfo = {0};
    int32_t contactId = 0;

    if (NULL == tel || '\0' == tel[0])
    {
        return 0;
    }

    if (OK == getContactInfoByTelNumber(tel, &cinfo, NULL, NULL))
    {
        contactId = cinfo.id;
    }
    fcmsGroupCallContactInfoGroupListFree(&cinfo);
    return contactId;
}

/* 优先按指定 contectId 原地更新联系人；失败返回 0，调用方可再走按号码兜底。 */
STATIC int32_t fcmsGroupCallMemberContactUpdateById(int32_t contactId, const char *name, const char *tel,
                                                    int32_t sipLine)
{
    contactInfo_t cinfo = {0};

    if (contactId <= 0 || NULL == name || NULL == tel || '\0' == tel[0])
    {
        return 0;
    }

    if (OK != fcmsGroupCallMemberContactGetById(contactId, &cinfo))
    {
        return 0;
    }

    snprintf(cinfo.name, sizeof(cinfo.name), "%s", name);
    snprintf(cinfo.tel1, sizeof(cinfo.tel1), "%s", tel);
    cinfo.line = sipLine;
    if (CONTACT_ADD_SUCCESS != setContactInfo(&cinfo, NULL, NULL))
    {
        logWarn(gFcmsGroupCallLog, "%s: setContactInfo failed id=%d name[%s] tel[%s]", __FUNCTION__,
                (int)contactId, name, tel);
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return 0;
    }

    contactId = cinfo.id;
    fcmsGroupCallContactInfoGroupListFree(&cinfo);
    return contactId;
}

/* MQTT/DB 成员同步到系统通讯录：优先复用旧 contectId，失败时再按号码增改联系人并返回联系人 id。 */
STATIC int32_t fcmsGroupCallMemberContactUpsertByNameAndNumber(const char *name, const char *tel,
                                                               int32_t sipLine, int32_t preferredContactId)
{
    contactInfo_t cinfo = {0};
    addContactResult_e addRet = CONTACT_ADD_ERROR;

    if (NULL == name || NULL == tel || '\0' == tel[0])
    {
        return 0;
    }

    if (preferredContactId > 0)
    {
        preferredContactId = fcmsGroupCallMemberContactUpdateById(preferredContactId, name, tel, sipLine);
        if (preferredContactId > 0)
        {
            return preferredContactId;
        }
    }

    memset(&cinfo, 0, sizeof(cinfo));
    snprintf(cinfo.name, sizeof(cinfo.name), "%s", name);
    snprintf(cinfo.tel1, sizeof(cinfo.tel1), "%s", tel);
    cinfo.line = sipLine;

    addRet = addContact(&cinfo, NULL, NULL);
    if (CONTACT_ADD_SUCCESS == addRet)
    {
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return fcmsGroupCallMemberContactIdGetByTel(tel);
    }

    if (CONTACT_EXISTING == addRet)
    {
        memset(&cinfo, 0, sizeof(cinfo));
        if (OK != getContactInfoByTelNumber(tel, &cinfo, NULL, NULL))
        {
            logWarn(gFcmsGroupCallLog, "%s: getContactInfoByTelNumber failed tel[%s]", __FUNCTION__, tel);
            fcmsGroupCallContactInfoGroupListFree(&cinfo);
            return 0;
        }

        snprintf(cinfo.name, sizeof(cinfo.name), "%s", name);
        snprintf(cinfo.tel1, sizeof(cinfo.tel1), "%s", tel);
        cinfo.line = sipLine;
        if (CONTACT_ADD_SUCCESS != setContactInfo(&cinfo, NULL, NULL))
        {
            logWarn(gFcmsGroupCallLog, "%s: setContactInfo failed name[%s] tel[%s]", __FUNCTION__, name, tel);
        }
        else
        {
            int32_t contactId = cinfo.id;
            fcmsGroupCallContactInfoGroupListFree(&cinfo);
            return contactId;
        }
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return 0;
    }

    if (CONTACT_FULL == addRet)
    {
        logWarn(gFcmsGroupCallLog, "%s: contact full, skip name[%s] tel[%s]", __FUNCTION__, name, tel);
        return 0;
    }

    logWarn(gFcmsGroupCallLog, "%s: addContact ret=%d name[%s] tel[%s]", __FUNCTION__, (int)addRet, name, tel);
    return 0;
}

/* MQTT 成员：按当前 gCallMode 写入或更新系统通讯录，并返回联系人 id。 */
STATIC int32_t fcmsGroupCallMemberContactUpsert(pnpMqttGroupCallRuleContact_t *row,
                                                int32_t preferredContactId)
{
    const char *contactNumber = NULL;

    if (NULL == row)
    {
        return 0;
    }

    contactNumber = fcmsGroupCallRuleContactDeviceContactNumberGet(row, fcmsPnpCallModeGet());
    return fcmsGroupCallMemberContactUpsertByNameAndNumber(row->name, contactNumber, row->sipLine,
                                                           preferredContactId);
}

/* DB 云端成员：按指定呼叫模式写入或更新系统通讯录，并返回联系人 id。 */
STATIC int32_t fcmsGroupCallMemberContactUpsertByDbInfo(fcmsGroupCallEntry_t *dbInfo,
                                                        pnpMqttCallMode_e callMode)
{
    const char *contactNumber = NULL;

    if (NULL == dbInfo)
    {
        return 0;
    }

    contactNumber = fcmsGroupCallEntryDeviceContactNumberGet(dbInfo, callMode);
    return fcmsGroupCallMemberContactUpsertByNameAndNumber(dbInfo->name, contactNumber, dbInfo->sipLine,
                                                           dbInfo->contectId);
}

/* 按号码删除系统通讯录联系人 */
STATIC void fcmsGroupCallMemberContactDelByTel(const char *tel)
{
    contactInfo_t cinfo = {0};

    if (NULL == tel || '\0' == tel[0])
    {
        return;
    }

    if (OK != getContactInfoByTelNumber(tel, &cinfo, NULL, NULL))
    {
        return;
    }

    if (OK != delContact(cinfo.id, NULL, NULL))
    {
        logWarn(gFcmsGroupCallLog, "%s: delContact id=%d tel[%s] failed", __FUNCTION__, (int)cinfo.id, tel);
    }
    fcmsGroupCallContactInfoGroupListFree(&cinfo);
}

/* 优先按 contect_id 删除系统通讯录联系人；缺失时回退按 sip/ip/rule 逐个删除。 */
STATIC void fcmsGroupCallMemberContactDelByDbInfo(fcmsGroupCallEntry_t *dbInfo)
{
    contactInfo_t cinfo = {0};

    if (NULL == dbInfo)
    {
        return;
    }

    if (dbInfo->contectId > 0 && OK == fcmsGroupCallMemberContactGetById(dbInfo->contectId, &cinfo))
    {
        if (OK != delContact(cinfo.id, NULL, NULL))
        {
            logWarn(gFcmsGroupCallLog, "%s: delContact id=%d failed", __FUNCTION__, (int)cinfo.id);
        }
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return;
    }

    fcmsGroupCallMemberContactDelByTel(dbInfo->sipNumber);
    if ('\0' != dbInfo->ip[0] && 0 != strcmp(dbInfo->ip, dbInfo->sipNumber))
    {
        fcmsGroupCallMemberContactDelByTel(dbInfo->ip);
    }
    if ('\0' != dbInfo->rule[0] && 0 != strcmp(dbInfo->rule, dbInfo->sipNumber)
        && 0 != strcmp(dbInfo->rule, dbInfo->ip))
    {
        fcmsGroupCallMemberContactDelByTel(dbInfo->rule);
    }
}

/* 按 contect_id 定位云端成员联系人并切换号码；找不到时补建并回写 contect_id。 */
STATIC status_t fcmsGroupCallMemberContactSyncOne(fcmsGroupCallEntry_t *dbInfo,
                                                  pnpMqttCallMode_e callMode)
{
    contactInfo_t cinfo = {0};
    const char *contactNumber = NULL;
    int32_t contactId = 0;

    if (NULL == dbInfo)
    {
        return ERROR;
    }

    contactNumber = fcmsGroupCallEntryDeviceContactNumberGet(dbInfo, callMode);
    if (NULL == contactNumber || '\0' == contactNumber[0])
    {
        return ERROR;
    }

    if (dbInfo->contectId > 0 && OK == fcmsGroupCallMemberContactGetById(dbInfo->contectId, &cinfo))
    {
        snprintf(cinfo.name, sizeof(cinfo.name), "%s", dbInfo->name);
        snprintf(cinfo.tel1, sizeof(cinfo.tel1), "%s", contactNumber);
        cinfo.line = dbInfo->sipLine;
        if (CONTACT_ADD_SUCCESS != setContactInfo(&cinfo, NULL, NULL))
        {
            logWarn(gFcmsGroupCallLog, "%s: setContactInfo failed id=%d tel[%s]", __FUNCTION__,
                    (int)cinfo.id, contactNumber);
            fcmsGroupCallContactInfoGroupListFree(&cinfo);
            return ERROR;
        }
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return OK;
    }

    contactId = fcmsGroupCallMemberContactUpsertByDbInfo(dbInfo, callMode);
    if (contactId <= 0)
    {
        return ERROR;
    }
    if (contactId != dbInfo->contectId)
    {
        dbInfo->contectId = contactId;
        if (OK != fcmsGroupCallDbInfoSetById(dbInfo->id, dbInfo))
        {
            logWarn(gFcmsGroupCallLog, "%s: update contectId failed dbId=%d contactId=%d", __FUNCTION__,
                    (int)dbInfo->id, (int)contactId);
            return ERROR;
        }
    }

    return OK;
}

/** MQTT 群呼规则成员行 deviceType：是否为房间下合法子类型（与 fcmsGroupCallEntryType_e 一致：室内机/门禁/联系人/手机 App）。
 *  用于群呼库子节点写入，以及成员系统通讯录的增删、同步（fcmsGroupCallRuleBlockApplySet / Del 等路径）。 */
STATIC bool_t fcmsGroupCallRuleMqttMemberChildEntryTypeOk(int32_t deviceType)
{
    return (FCMS_GROUP_CALL_TYPE_INDOOR == deviceType || FCMS_GROUP_CALL_TYPE_ACCESS == deviceType
            || FCMS_GROUP_CALL_TYPE_CONTACT == deviceType || FCMS_GROUP_CALL_TYPE_PHONE_APP == deviceType)
               ? TRUE
               : FALSE;
}

/* MQTT 规则块中是否已包含指定成员键值（任意成员行，按 rule/mac 对应的 number 匹配） */
STATIC bool_t fcmsGroupCallBlockContainsMemberNumber(pnpMqttGroupCallRuleBlock_t *block, const char *number)
{
    pnpMqttGroupCallRuleContact_t *row = NULL;
    int32_t ci = 0;
    int32_t nContact = 0;

    if (NULL == block || NULL == block->contactList || NULL == number || '\0' == number[0])
    {
        return FALSE;
    }

    nContact = 0;
    while (FALSE == uListEol(block->contactList, nContact))
    {
        nContact++;
    }

    for (ci = 1; ci < nContact; ci++)
    {
        row = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, ci);
        if (NULL == row || '\0' == row->number[0])
        {
            continue;
        }
        if (0 == strcmp(row->number, number))
        {
            return TRUE;
        }
    }

    return FALSE;
}

/* 应用新块前：删除 DB 中已不在块内的云端子联系人对应系统通讯录 */
STATIC void fcmsGroupCallRemovedMemberContactsDelBeforeSubtree(pnpMqttGroupCallRuleBlock_t *block,
                                                               pnpMqttGroupCallRuleContact_t *header)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    fcmsGroupCallEntry_t dbInfo = {0};

    if (NULL == block || NULL == header || '\0' == header->number[0])
    {
        return;
    }

    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = 0; i < dbSize; i++)
    {
        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &dbInfo))
        {
            continue;
        }
        if (FCMS_PNP_SOURCE_CLOUD != dbInfo.source)
        {
            continue;
        }
        if (FALSE == fcmsGroupCallDbInfoIsChildType(&dbInfo))
        {
            continue;
        }
        if (0 != strcmp(dbInfo.parentRule, header->number))
        {
            continue;
        }
        if ('\0' == dbInfo.rule[0])
        {
            continue;
        }
        if (TRUE == fcmsGroupCallBlockContainsMemberNumber(block, dbInfo.rule))
        {
            continue;
        }

        fcmsGroupCallMemberContactDelByDbInfo(&dbInfo);
    }
}

/* 删除块内所有成员拨号号码对应的系统通讯录条目 */
STATIC void fcmsGroupCallBlockMemberContactsDel(pnpMqttGroupCallRuleBlock_t *block)
{
    pnpMqttGroupCallRuleContact_t *row = NULL;
    pnpMqttGroupCallRuleContact_t *header = NULL;
    fcmsGroupCallEntry_t dbInfo = {0};
    int32_t ci = 0;
    int32_t nContact = 0;

    if (NULL == block || NULL == block->contactList)
    {
        return;
    }

    header = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, 0);
    if (NULL == header)
    {
        return;
    }

    nContact = 0;
    while (FALSE == uListEol(block->contactList, nContact))
    {
        nContact++;
    }

    for (ci = 1; ci < nContact; ci++)
    {
        row = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, ci);
        if (NULL == row || FALSE == fcmsGroupCallRuleMqttMemberChildEntryTypeOk(row->deviceType))
        {
            continue;
        }

        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK == fcmsGroupCallDbInfoGet(row->number, header->number, FCMS_PNP_SOURCE_CLOUD, &dbInfo))
        {
            fcmsGroupCallMemberContactDelByDbInfo(&dbInfo);
            continue;
        }

        fcmsGroupCallMemberContactDelByTel(fcmsGroupCallRuleContactDeviceContactNumberGet(
            row, fcmsPnpCallModeGet()));
    }
}

/* MQTT 下发整树：删旧子树、写楼栋/房间/子项并同步成员通讯录 */
STATIC void fcmsGroupCallRuleBlockApplySet(pnpMqttGroupCallRuleBlock_t *block)
{
    pnpMqttGroupCallRuleContact_t *header = NULL;
    pnpMqttGroupCallRuleContact_t *row = NULL;
    fcmsGroupCallEntry_t rowInfo = {0};
    int32_t *oldContactIdList = NULL;
    char oldParent[FCMS_GROUP_CALL_PARENT_RULE_LEN] = {0};
    int32_t ci = 0;
    int32_t nContact = 0;

    if (NULL == block || NULL == block->contactList)
    {
        return;
    }

    header = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, 0);
    if (NULL == header || FCMS_GROUP_CALL_MQTT_HEADER_DEVICE_TYPE_ROOM != header->deviceType)
    {
        logWarn(gFcmsGroupCallLog, "%s: block missing room header", __FUNCTION__);
        return;
    }

    (void)fcmsGroupCallCloudRoomOldParentGet(header->name, oldParent, sizeof(oldParent));

    nContact = 0;
    while (FALSE == uListEol(block->contactList, nContact))
    {
        nContact++;
    }

    oldContactIdList = (int32_t *)calloc((size_t)nContact, sizeof(int32_t));
    if (NULL == oldContactIdList)
    {
        logError(gFcmsGroupCallLog, "%s: calloc oldContactIdList failed count=%d", __FUNCTION__, (int)nContact);
        return;
    }

    for (ci = 1; ci < nContact; ci++)
    {
        row = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, ci);
        if (NULL == row || FALSE == fcmsGroupCallRuleMqttMemberChildEntryTypeOk(row->deviceType))
        {
            continue;
        }
        oldContactIdList[ci] = fcmsGroupCallCloudChildContactIdGet(header->number, row->number);
    }

    fcmsGroupCallRemovedMemberContactsDelBeforeSubtree(block, header);

    fcmsGroupCallMqttRuleCloudDeleteSubtree(header->name, header->number);

    if (NULL != header->belongGroup && '\0' != header->belongGroup[0])
    {
        fcmsGroupCallBuildingCloudEnsure(header->belongGroup, block->buildingName);
    }

    memset(&rowInfo, 0, sizeof(rowInfo));
    uStrSafeCopy(rowInfo.name, (int32_t)sizeof(rowInfo.name), header->name);
    uStrSafeCopy(rowInfo.rule, (int32_t)sizeof(rowInfo.rule), header->number);
    fcmsGroupCallAliasBuildByName(header->name, rowInfo.alias, (int32_t)sizeof(rowInfo.alias));
    if (NULL != header->belongGroup && '\0' != header->belongGroup[0])
    {
        uStrSafeCopy(rowInfo.parentRule, (int32_t)sizeof(rowInfo.parentRule), header->belongGroup);
    }
    else
    {
        rowInfo.parentRule[0] = '\0';
    }
    rowInfo.type = FCMS_GROUP_CALL_TYPE_ROOM;
    rowInfo.source = FCMS_PNP_SOURCE_CLOUD;
    rowInfo.sipLine = header->sipLine;
    uStrSafeCopy(rowInfo.custom, (int32_t)sizeof(rowInfo.custom), header->custom);
    if (OK != fcmsGroupCallDbInfoAdd(&rowInfo))
    {
        logError(gFcmsGroupCallLog, "%s: add room name[%s] failed.", __FUNCTION__, header->name);
        free(oldContactIdList);
        return;
    }

    for (ci = 1; ci < nContact; ci++)
    {
        int32_t contactId = 0;

        row = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, ci);
        if (NULL == row)
        {
            continue;
        }
        if (FALSE == fcmsGroupCallRuleMqttMemberChildEntryTypeOk(row->deviceType))
        {
            continue;
        }

        memset(&rowInfo, 0, sizeof(rowInfo));
        uStrSafeCopy(rowInfo.name, (int32_t)sizeof(rowInfo.name), row->name);
        uStrSafeCopy(rowInfo.rule, (int32_t)sizeof(rowInfo.rule), row->number);
        fcmsGroupCallAliasBuildByName(row->name, rowInfo.alias, (int32_t)sizeof(rowInfo.alias));
        uStrSafeCopy(rowInfo.parentRule, (int32_t)sizeof(rowInfo.parentRule), header->number);
        rowInfo.type = (fcmsGroupCallEntryType_e)row->deviceType;
        rowInfo.source = FCMS_PNP_SOURCE_CLOUD;
        rowInfo.sipLine = row->sipLine;
        uStrSafeCopy(rowInfo.ip, (int32_t)sizeof(rowInfo.ip), row->ip);
        uStrSafeCopy(rowInfo.sipNumber, (int32_t)sizeof(rowInfo.sipNumber), row->sipNumber);
        uStrSafeCopy(rowInfo.custom, (int32_t)sizeof(rowInfo.custom), row->custom);
        contactId = fcmsGroupCallMemberContactUpsert(row, oldContactIdList[ci]);
        rowInfo.contectId = contactId;
        if (OK != fcmsGroupCallDbInfoAdd(&rowInfo))
        {
            logError(gFcmsGroupCallLog, "%s: add child name[%s] failed.", __FUNCTION__, row->name);
        }
    }

    free(oldContactIdList);
    oldContactIdList = NULL;

    if ('\0' != oldParent[0])
    {
        if (NULL == header->belongGroup || '\0' == header->belongGroup[0]
            || 0 != strcmp(oldParent, header->belongGroup))
        {
            fcmsGroupCallBuildingCloudRemoveIfUnused(oldParent);
        }
    }
}

/* MQTT 删除块：删成员通讯录、删云端子树并尝试移除空楼栋 */
STATIC void fcmsGroupCallRuleBlockApplyDel(pnpMqttGroupCallRuleBlock_t *block)
{
    pnpMqttGroupCallRuleContact_t *header = NULL;
    const char *childKey = NULL;
    char oldParent[FCMS_GROUP_CALL_PARENT_RULE_LEN] = {0};

    if (NULL == block || NULL == block->contactList)
    {
        return;
    }

    header = (pnpMqttGroupCallRuleContact_t *)uListGet(block->contactList, 0);
    if (NULL == header || FCMS_GROUP_CALL_MQTT_HEADER_DEVICE_TYPE_ROOM != header->deviceType)
    {
        logWarn(gFcmsGroupCallLog, "%s: del block missing room header", __FUNCTION__);
        return;
    }

    (void)fcmsGroupCallCloudRoomOldParentGet(header->name, oldParent, sizeof(oldParent));

    fcmsGroupCallBlockMemberContactsDel(block);

    childKey = header->number;
    if (NULL == childKey || '\0' == childKey[0])
    {
        childKey = header->name;
    }

    fcmsGroupCallMqttRuleCloudDeleteSubtree(header->name, childKey);

    if ('\0' != oldParent[0])
    {
        fcmsGroupCallBuildingCloudRemoveIfUnused(oldParent);
    }
}

/* 持锁批量应用 MQTT 下发的群组规则块列表（增或删） */
status_t fcmsGroupCallRuleMqttApply(int32_t mqttListAction, ulist_t *ruleList)
{
    int32_t pos = 0;
    pnpMqttGroupCallRuleBlock_t *block = NULL;
    bool_t batchStarted = FALSE;
    status_t ret = OK;

    if (NULL == ruleList)
    {
        logError(gFcmsGroupCallLog, "%s: ruleList is NULL", __FUNCTION__);
        return ERROR;
    }

    if (FCMS_GROUP_CALL_MQTT_ACTION_SET != mqttListAction
        && FCMS_GROUP_CALL_MQTT_ACTION_DEL != mqttListAction)
    {
        logError(gFcmsGroupCallLog, "%s: invalid action=%d", __FUNCTION__, (int)mqttListAction);
        return ERROR;
    }

    if (FALSE == gFcmsGroupCallMutexReady)
    {
        logError(gFcmsGroupCallLog, "%s: mutex not initialized", __FUNCTION__);
        return ERROR;
    }

    (void)pthread_mutex_lock(&gFcmsGroupCallDataMutex);

    if (OK != fcmsGroupCallDbBatchBegin())
    {
        logError(gFcmsGroupCallLog, "%s: batch begin failed", __FUNCTION__);
        (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);
        return ERROR;
    }
    batchStarted = TRUE;

    pos = 0;
    while (FALSE == uListEol(ruleList, pos))
    {
        block = (pnpMqttGroupCallRuleBlock_t *)uListGet(ruleList, pos);
        pos++;
        if (NULL == block)
        {
            continue;
        }
        if (FCMS_GROUP_CALL_MQTT_ACTION_SET == mqttListAction)
        {
            fcmsGroupCallRuleBlockApplySet(block);
        }
        else
        {
            fcmsGroupCallRuleBlockApplyDel(block);
        }
    }

    if (TRUE == batchStarted && OK != fcmsGroupCallDbBatchEnd())
    {
        logError(gFcmsGroupCallLog, "%s: batch end failed", __FUNCTION__);
        ret = ERROR;
    }

    (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);

    if (OK == ret)
    {
        fcmsPnpGroupCallConfigSyncReason_e syncReason = FCMS_PNP_GROUP_CALL_CONFIG_SYNC_REASON_OTHER;
        uEventRaise(FCMS_PNP_GROUP_CALL_CONFIG_SYNCED_EVENT, &syncReason, sizeof(syncReason));
    }

    return ret;
}

status_t fcmsGroupCallMemberContactSyncByCallMode(int32_t callMode)
{
    int32_t dbSize = 0;
    int32_t i = 0;
    fcmsGroupCallEntry_t dbInfo = {0};
    status_t ret = OK;

    if (FALSE == gFcmsGroupCallMutexReady)
    {
        logError(gFcmsGroupCallLog, "%s: mutex not initialized", __FUNCTION__);
        return ERROR;
    }

    (void)pthread_mutex_lock(&gFcmsGroupCallDataMutex);
    dbSize = fcmsGroupCallDbListTotalGet();
    for (i = 0; i < dbSize; i++)
    {
        memset(&dbInfo, 0, sizeof(dbInfo));
        if (OK != fcmsGroupCallDbInfoGetByIndex(i, &dbInfo))
        {
            continue;
        }
        if (FCMS_PNP_SOURCE_CLOUD != dbInfo.source || FALSE == fcmsGroupCallDbInfoIsChildType(&dbInfo))
        {
            continue;
        }
        if (OK != fcmsGroupCallMemberContactSyncOne(&dbInfo, callMode))
        {
            ret = ERROR;
        }
    }
    (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);

    return ret;
}
