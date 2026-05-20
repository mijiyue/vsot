#include "fcmsGroupCall.h"
#include "fcmsPnpDb.h"
#include "fcmsPnpMain.h"
#include "logApi.h"
#include "pfmContact.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    fcmsGroupCallEntry_t *list;
    int32_t count;
} fcmsGroupCallSnapshot_t;

STATIC void fcmsGroupCallSnapshotFree(fcmsGroupCallSnapshot_t *snapshot);
STATIC int32_t fcmsGroupCallSnapshotFindIndex(fcmsGroupCallSnapshot_t *snapshot, fcmsGroupCallEntry_t *info);
STATIC int32_t fcmsGroupCallSnapshotCloudContactFindIndexById(fcmsGroupCallSnapshot_t *snapshot, int32_t contactId);
STATIC status_t fcmsGroupCallSnapshotAppendOrReplace(fcmsGroupCallSnapshot_t *snapshot, fcmsGroupCallEntry_t *info);
STATIC status_t fcmsGroupCallContactSnapshotBuild(fcmsGroupCallSnapshot_t *snapshot, int32_t *groupRowCount,
                                                  int32_t *contactEntryCount);
STATIC status_t fcmsGroupCallDbAllSnapshotLoad(fcmsGroupCallSnapshot_t *snapshot, int32_t *dbTotalCount);
STATIC status_t fcmsGroupCallDbSnapshotLoad(fcmsGroupCallSnapshot_t *snapshot, int32_t *dbTotalCount);
STATIC void fcmsGroupCallContactInfoGroupListFree(contactInfo_t *cinfo);
STATIC status_t fcmsGroupCallMemberContactIpSyncById(int32_t contactId, const char *ip);
STATIC status_t fcmsGroupCallDbIpSyncByMacLocked(const char *mac, const char *ip);

/* 释放快照 list 堆内存并清零条数 */
STATIC void fcmsGroupCallSnapshotFree(fcmsGroupCallSnapshot_t *snapshot)
{
    if (NULL == snapshot)
    {
        return;
    }

    free(snapshot->list);
    snapshot->list = NULL;
    snapshot->count = 0;
}

/* 联系人项按 source/contectId/parentRule 定位，避免同一联系人落多个分组时互相覆盖；其余项按 source/rule/parentRule 定位同键项。 */
STATIC int32_t fcmsGroupCallSnapshotFindIndex(fcmsGroupCallSnapshot_t *snapshot, fcmsGroupCallEntry_t *info)
{
    int32_t i = 0;

    if (NULL == snapshot || NULL == info)
    {
        return ERROR;
    }

    for (i = 0; i < snapshot->count; i++)
    {
        if (FCMS_GROUP_CALL_TYPE_CONTACT == info->type && info->contectId > 0)
        {
            if (FCMS_GROUP_CALL_TYPE_CONTACT != snapshot->list[i].type)
            {
                continue;
            }
            if (snapshot->list[i].source != info->source)
            {
                continue;
            }
            if (snapshot->list[i].contectId != info->contectId)
            {
                continue;
            }
            if (0 != strcmp(snapshot->list[i].parentRule, info->parentRule))
            {
                continue;
            }
            return i;
        }

        /* 非联系人项继续按来源、规则号、父规则匹配快照项，用于去重/原地更新同一条键 */
        if (snapshot->list[i].source != info->source)
        {
            continue;
        }
        if (0 != strcmp(snapshot->list[i].rule, info->rule))
        {
            continue;
        }
        if (0 != strcmp(snapshot->list[i].parentRule, info->parentRule))
        {
            continue;
        }
        return i;
    }

    return ERROR;
}

/* 按 contectId 查找 DB 快照中的云端条目，用于跳过 MQTT 下发后写入联系人表的重复本地新增。 */
STATIC int32_t fcmsGroupCallSnapshotCloudContactFindIndexById(fcmsGroupCallSnapshot_t *snapshot, int32_t contactId)
{
    int32_t i = 0;

    if (NULL == snapshot || contactId <= 0)
    {
        return ERROR;
    }

    for (i = 0; i < snapshot->count; i++)
    {
        if (FCMS_PNP_SOURCE_CLOUD != snapshot->list[i].source)
        {
            continue;
        }
        if (snapshot->list[i].contectId != contactId)
        {
            continue;
        }
        return i;
    }

    return ERROR;
}

/* 快照中同键则覆盖，否则 realloc 追加一条 */
STATIC status_t fcmsGroupCallSnapshotAppendOrReplace(fcmsGroupCallSnapshot_t *snapshot, fcmsGroupCallEntry_t *info)
{
    fcmsGroupCallEntry_t *newList = NULL;
    int32_t index = 0;

    if (NULL == snapshot || NULL == info)
    {
        return ERROR;
    }

    index = fcmsGroupCallSnapshotFindIndex(snapshot, info);
    if (index >= 0)
    {
        snapshot->list[index] = *info;
        return OK;
    }

    newList = (fcmsGroupCallEntry_t *)realloc(snapshot->list,
                                              sizeof(fcmsGroupCallEntry_t) * (snapshot->count + 1));
    if (NULL == newList)
    {
        return ERROR;
    }

    snapshot->list = newList;
    snapshot->list[snapshot->count] = *info;
    snapshot->count++;
    return OK;
}

/* 从本地分组与通讯录构建「期望」群组呼叫快照，用于与 DB 对账；ROOM(type=1) 仅在有至少一名有效成员时生成 */
STATIC status_t fcmsGroupCallContactSnapshotBuild(fcmsGroupCallSnapshot_t *snapshot, int32_t *groupRowCount,
                                                  int32_t *contactEntryCount)
{
    int32_t contactNum = 0;
    int32_t i = 0;
    int32_t gi = 0;
    int32_t roomIndex = 0;
    groupInfo_t ginfo = {0};
    contactInfo_t cinfo = {0};
    fcmsGroupCallEntry_t row = {0};

    if (NULL == snapshot || NULL == groupRowCount || NULL == contactEntryCount)
    {
        return ERROR;
    }

    *groupRowCount = 0;
    *contactEntryCount = 0;

    contactNum = getContactNum(NULL, NULL);
    if (contactNum < 0)
    {
        logWarn(gFcmsGroupCallLog, "%s: getContactNum failed, treat as empty.", __FUNCTION__);
        contactNum = 0;
    }

    for (i = 0; i < contactNum; i++)
    {
        memset(&cinfo, 0, sizeof(cinfo));
        if (OK != getContactInfoByIndex(i, &cinfo, NULL, NULL))
        {
            if (NULL != cinfo.groupIdList.id)
            {
                free(cinfo.groupIdList.id);
                cinfo.groupIdList.id = NULL;
            }
            continue;
        }

        if (0 == strlen(cinfo.tel1))
        {
            if (NULL != cinfo.groupIdList.id)
            {
                free(cinfo.groupIdList.id);
                cinfo.groupIdList.id = NULL;
            }
            continue;
        }

        if (strlen(cinfo.tel1) >= sizeof(row.rule))
        {
            logWarn(gFcmsGroupCallLog, "%s: tel1 truncated to rule field, contact name[%s].", __FUNCTION__, cinfo.name);
        }

        if (NULL != cinfo.groupIdList.id && cinfo.groupIdList.num > 0)
        {
            for (gi = 0; gi < cinfo.groupIdList.num; gi++)
            {
                memset(&ginfo, 0, sizeof(ginfo));
                if (OK != getGroupInfo(cinfo.groupIdList.id[gi], &ginfo, NULL, NULL))
                {
                    continue;
                }

                if (0 == strlen(ginfo.name))
                {
                    continue;
                }

                if (strlen(ginfo.name) >= sizeof(row.parentRule))
                {
                    logWarn(gFcmsGroupCallLog, "%s: group name truncated in parentRule, groupId[%d].",
                            __FUNCTION__, (int)cinfo.groupIdList.id[gi]);
                }

                memset(&row, 0, sizeof(row));
                row.type = FCMS_GROUP_CALL_TYPE_ROOM;
                row.source = FCMS_PNP_SOURCE_LOCAL;
                row.sipLine = FCMS_GROUP_CALL_SIP_LINE_AUTO;
                snprintf(row.name, sizeof(row.name), "%s", ginfo.name);
                snprintf(row.rule, sizeof(row.rule), "%s", ginfo.name);
                fcmsGroupCallAliasBuildByName(ginfo.name, row.alias, (int32_t)sizeof(row.alias));
                row.parentRule[0] = '\0';
                roomIndex = fcmsGroupCallSnapshotFindIndex(snapshot, &row);
                if (roomIndex < 0)
                {
                    if (OK != fcmsGroupCallSnapshotAppendOrReplace(snapshot, &row))
                    {
                        if (NULL != cinfo.groupIdList.id)
                        {
                            free(cinfo.groupIdList.id);
                            cinfo.groupIdList.id = NULL;
                        }
                        return ERROR;
                    }
                    (*groupRowCount)++;
                }

                memset(&row, 0, sizeof(row));
                row.type = FCMS_GROUP_CALL_TYPE_CONTACT;
                row.source = FCMS_PNP_SOURCE_LOCAL;
                row.sipLine = cinfo.line;
                row.contectId = cinfo.id;
                snprintf(row.name, sizeof(row.name), "%s", cinfo.name);
                snprintf(row.rule, sizeof(row.rule), "%s", cinfo.tel1);
                snprintf(row.ip, sizeof(row.ip), "%s", cinfo.tel1);
                snprintf(row.sipNumber, sizeof(row.sipNumber), "%s", cinfo.tel1);
                snprintf(row.alias, sizeof(row.alias), "%s", cinfo.alias);
                snprintf(row.parentRule, sizeof(row.parentRule), "%s", ginfo.name);

                if (OK != fcmsGroupCallSnapshotAppendOrReplace(snapshot, &row))
                {
                    if (NULL != cinfo.groupIdList.id)
                    {
                        free(cinfo.groupIdList.id);
                        cinfo.groupIdList.id = NULL;
                    }
                    return ERROR;
                }

                (*contactEntryCount)++;
            }
        }
        else
        {
            memset(&row, 0, sizeof(row));
            row.type = FCMS_GROUP_CALL_TYPE_CONTACT;
            row.source = FCMS_PNP_SOURCE_LOCAL;
            row.sipLine = cinfo.line;
            row.contectId = cinfo.id;
            snprintf(row.name, sizeof(row.name), "%s", cinfo.name);
            snprintf(row.rule, sizeof(row.rule), "%s", cinfo.tel1);
            snprintf(row.ip, sizeof(row.ip), "%s", cinfo.tel1);
            snprintf(row.sipNumber, sizeof(row.sipNumber), "%s", cinfo.tel1);
            snprintf(row.alias, sizeof(row.alias), "%s", cinfo.alias);
            row.parentRule[0] = '\0';

            if (OK != fcmsGroupCallSnapshotAppendOrReplace(snapshot, &row))
            {
                if (NULL != cinfo.groupIdList.id)
                {
                    free(cinfo.groupIdList.id);
                    cinfo.groupIdList.id = NULL;
                }
                return ERROR;
            }

            (*contactEntryCount)++;
        }

        if (NULL != cinfo.groupIdList.id)
        {
            free(cinfo.groupIdList.id);
            cinfo.groupIdList.id = NULL;
        }
    }

    return OK;
}

/* 从 DB 拉全量群呼表填入 snapshot，用于识别 MQTT 下发后已写入联系人表的云端成员。 */
STATIC status_t fcmsGroupCallDbAllSnapshotLoad(fcmsGroupCallSnapshot_t *snapshot, int32_t *dbTotalCount)
{
    int32_t totalCount = 0;

    if (NULL == snapshot || NULL == dbTotalCount)
    {
        return ERROR;
    }

    if (OK != fcmsGroupCallDbAllInfoGet(&snapshot->list, &totalCount))
    {
        return ERROR;
    }

    snapshot->count = totalCount;
    *dbTotalCount = totalCount;
    return OK;
}

/* 从 DB 拉全量再筛出本机负责的房间与全部联系人项填入 snapshot，并回传 DB 总行数。 */
STATIC status_t fcmsGroupCallDbSnapshotLoad(fcmsGroupCallSnapshot_t *snapshot, int32_t *dbTotalCount)
{
    fcmsGroupCallEntry_t *list = NULL;
    int32_t totalCount = 0;
    int32_t i = 0;

    if (NULL == snapshot || NULL == dbTotalCount)
    {
        return ERROR;
    }

    if (OK != fcmsGroupCallDbAllInfoGet(&list, &totalCount))
    {
        return ERROR;
    }

    snapshot->list = list;
    snapshot->count = 0;
    for (i = 0; i < totalCount; i++)
    {
        /* 本地联系人变更同步时，联系人行不区分来源，房间行仍只对账本机维护的本地房间。 */
        if (FCMS_GROUP_CALL_TYPE_CONTACT == list[i].type
            || (FCMS_PNP_SOURCE_LOCAL == list[i].source && FCMS_GROUP_CALL_TYPE_ROOM == list[i].type))
        {
            snapshot->list[snapshot->count++] = list[i];
        }
    }

    if (0 == snapshot->count)
    {
        free(snapshot->list);
        snapshot->list = NULL;
    }

    *dbTotalCount = totalCount;
    return OK;
}

/* 释放 getContactInfo 返回的 groupIdList 堆内存。 */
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

/* 本地呼叫模式下，按 contectId 回写系统联系人号码为最新 ip。 */
STATIC status_t fcmsGroupCallMemberContactIpSyncById(int32_t contactId, const char *ip)
{
    contactInfo_t cinfo = {0};

    if (contactId <= 0 || NULL == ip || '\0' == ip[0])
    {
        return ERROR;
    }

    if (OK != getContactInfo(contactId, &cinfo, NULL, NULL))
    {
        return ERROR;
    }

    if (0 == strcmp(cinfo.tel1, ip))
    {
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return OK;
    }

    snprintf(cinfo.tel1, sizeof(cinfo.tel1), "%s", ip);
    if (CONTACT_ADD_SUCCESS != setContactInfo(&cinfo, NULL, NULL))
    {
        fcmsGroupCallContactInfoGroupListFree(&cinfo);
        return ERROR;
    }

    fcmsGroupCallContactInfoGroupListFree(&cinfo);
    return OK;
}

/* 在已持有群呼数据锁的前提下，按成员键值 mac 扫描群呼表并回写最新 ip。 */
STATIC status_t fcmsGroupCallDbIpSyncByMacLocked(const char *mac, const char *ip)
{
    fcmsGroupCallEntry_t *list = NULL;
    int32_t count = 0;
    int32_t i = 0;
    int32_t updateCount = 0;
    int32_t contactUpdateCount = 0;
    status_t status = OK;

    if (NULL == mac || '\0' == mac[0] || NULL == ip || '\0' == ip[0])
    {
        return ERROR;
    }

    if (OK != fcmsGroupCallDbAllInfoGet(&list, &count))
    {
        return ERROR;
    }

    for (i = 0; i < count; i++)
    {
        if (FALSE == fcmsGroupCallDbInfoIsChildType(&list[i]))
        {
            continue;
        }
        if (0 != strcmp(list[i].rule, mac))
        {
            continue;
        }
        if (0 == strcmp(list[i].ip, ip))
        {
            continue;
        }

        snprintf(list[i].ip, sizeof(list[i].ip), "%s", ip);
        if (OK != fcmsGroupCallDbInfoSetById(list[i].id, &list[i]))
        {
            status = ERROR;
            continue;
        }

        if (PNP_MQTT_CALL_MODE_LOCAL == fcmsPnpCallModeGet())
        {
            if (OK != fcmsGroupCallMemberContactIpSyncById(list[i].contectId, ip))
            {
                logWarn(gFcmsGroupCallLog, "%s: sync contactId[%d] ip[%s] failed", __FUNCTION__,
                        (int)list[i].contectId, ip);
                status = ERROR;
            }
            else
            {
                contactUpdateCount++;
            }
        }
        updateCount++;
    }

    if (NULL != list)
    {
        free(list);
        list = NULL;
    }

    logInfo(gFcmsGroupCallLog, "%s: mac[%s] ip[%s] updateCount=%d contactUpdateCount=%d",
            __FUNCTION__, mac, ip, updateCount, contactUpdateCount);
    return status;
}

/* 局域网设备 IP 变更时，按 mac 命中群呼成员行并更新 ip 字段。 */
status_t fcmsGroupCallLanDeviceIpSync(const char *mac, const char *ip)
{
    status_t status = OK;

    if (NULL == mac || '\0' == mac[0] || NULL == ip || '\0' == ip[0])
    {
        logWarn(gFcmsGroupCallLog, "%s: invalid param.", __FUNCTION__);
        return ERROR;
    }

    if (FALSE == gFcmsGroupCallMutexReady)
    {
        logError(gFcmsGroupCallLog, "%s: mutex not initialized", __FUNCTION__);
        return ERROR;
    }

    (void)pthread_mutex_lock(&gFcmsGroupCallDataMutex);
    status = fcmsGroupCallDbIpSyncByMacLocked(mac, ip);
    (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);

    return status;
}

/* 期望快照与 DB 快照对账，批量增删改群组呼叫表 */
status_t fcmsGroupCallDbSync(void)
{
    int32_t groupRowCount = 0;
    int32_t contactEntryCount = 0;
    int32_t dbTotalCount = 0;
    int32_t i = 0;
    int32_t index = 0;
    long long totalStartMs = 0;
    status_t status = OK;
    bool_t batchStarted = FALSE;
    fcmsGroupCallEntry_t opInfo = {0};
    fcmsGroupCallSnapshot_t desiredSnapshot = {0};
    fcmsGroupCallSnapshot_t dbSnapshot = {0};
    fcmsGroupCallSnapshot_t dbAllSnapshot = {0};
    fcmsGroupCallSnapshot_t addSnapshot = {0};
    fcmsGroupCallSnapshot_t updateSnapshot = {0};
    fcmsGroupCallSnapshot_t deleteSnapshot = {0};

    if (FALSE == gFcmsGroupCallMutexReady)
    {
        logError(gFcmsGroupCallLog, "%s: mutex not initialized", __FUNCTION__);
        return ERROR;
    }

    (void)pthread_mutex_lock(&gFcmsGroupCallDataMutex);

    totalStartMs = fcmsGroupCallTimeMsGet();

    status = fcmsGroupCallContactSnapshotBuild(&desiredSnapshot, &groupRowCount, &contactEntryCount);
    if (OK != status)
    {
        goto cleanup;
    }
    status = fcmsGroupCallDbAllSnapshotLoad(&dbAllSnapshot, &dbTotalCount);
    if (OK != status)
    {
        goto cleanup;
    }
    status = fcmsGroupCallDbSnapshotLoad(&dbSnapshot, &dbTotalCount);
    if (OK != status)
    {
        goto cleanup;
    }

    for (i = 0; i < desiredSnapshot.count; i++)
    {
        index = fcmsGroupCallSnapshotFindIndex(&dbSnapshot, &desiredSnapshot.list[i]);
        if (index < 0)
        {
            if (FCMS_GROUP_CALL_TYPE_CONTACT == desiredSnapshot.list[i].type
                && fcmsGroupCallSnapshotCloudContactFindIndexById(&dbAllSnapshot,
                                                                  desiredSnapshot.list[i].contectId) >= 0)
            {
                continue;
            }

            if (OK != fcmsGroupCallSnapshotAppendOrReplace(&addSnapshot, &desiredSnapshot.list[i]))
            {
                status = ERROR;
                goto cleanup;
            }
            continue;
        }

        /* 本地联系人按 contectId 命中到云端记录时，保留云端数据，不参与本次同步。 */
        if (FCMS_GROUP_CALL_TYPE_CONTACT == desiredSnapshot.list[i].type
            && FCMS_PNP_SOURCE_CLOUD == dbSnapshot.list[index].source)
        {
            continue;
        }

        /* 库中已有同键记录时，若名称/规则/类型等与期望快照不一致则带原 id 记入待更新列表 */
        if (0 != strcmp(desiredSnapshot.list[i].name, dbSnapshot.list[index].name)
            || 0 != strcmp(desiredSnapshot.list[i].rule, dbSnapshot.list[index].rule)
            || 0 != strcmp(desiredSnapshot.list[i].parentRule, dbSnapshot.list[index].parentRule)
            || 0 != strcmp(desiredSnapshot.list[i].alias, dbSnapshot.list[index].alias)
            || 0 != strcmp(desiredSnapshot.list[i].custom, dbSnapshot.list[index].custom)
            || 0 != strcmp(desiredSnapshot.list[i].ip, dbSnapshot.list[index].ip)
            || 0 != strcmp(desiredSnapshot.list[i].sipNumber, dbSnapshot.list[index].sipNumber)
            || desiredSnapshot.list[i].type != dbSnapshot.list[index].type
            || desiredSnapshot.list[i].source != dbSnapshot.list[index].source
            || desiredSnapshot.list[i].sipLine != dbSnapshot.list[index].sipLine)
        {
            opInfo = desiredSnapshot.list[i];
            opInfo.id = dbSnapshot.list[index].id;
            if (OK != fcmsGroupCallSnapshotAppendOrReplace(&updateSnapshot, &opInfo))
            {
                status = ERROR;
                goto cleanup;
            }
        }
    }

    for (i = 0; i < dbSnapshot.count; i++)
    {
        index = fcmsGroupCallSnapshotFindIndex(&desiredSnapshot, &dbSnapshot.list[i]);
        if (index < 0)
        {
            if (OK != fcmsGroupCallSnapshotAppendOrReplace(&deleteSnapshot, &dbSnapshot.list[i]))
            {
                status = ERROR;
                goto cleanup;
            }
        }
    }

    if (addSnapshot.count > 0 || updateSnapshot.count > 0 || deleteSnapshot.count > 0)
    {
        status = fcmsGroupCallDbBatchBegin();
        if (OK != status)
        {
            goto cleanup;
        }
        batchStarted = TRUE;

        for (i = 0; i < deleteSnapshot.count; i++)
        {
            if (OK != fcmsGroupCallDbInfoDelById(deleteSnapshot.list[i].id))
            {
                logError(gFcmsGroupCallLog, "%s: delete rule[%s] failed.", __FUNCTION__,
                         deleteSnapshot.list[i].rule);
            }
        }

        for (i = 0; i < updateSnapshot.count; i++)
        {
            if (OK != fcmsGroupCallDbInfoSetById(updateSnapshot.list[i].id, &updateSnapshot.list[i]))
            {
                logError(gFcmsGroupCallLog, "%s: update rule[%s] failed.", __FUNCTION__,
                         updateSnapshot.list[i].rule);
            }
        }

        for (i = 0; i < addSnapshot.count; i++)
        {
            if (OK != fcmsGroupCallDbInfoAdd(&addSnapshot.list[i]))
            {
                logError(gFcmsGroupCallLog, "%s: add rule[%s] failed.", __FUNCTION__,
                         addSnapshot.list[i].rule);
            }
        }
    }

cleanup:
    if (TRUE == batchStarted)
    {
        fcmsGroupCallDbBatchEnd();
    }

    logInfo(gFcmsGroupCallLog, "%s: totalCost=%lldms groups=%d contactRows=%d",
            __FUNCTION__, fcmsGroupCallTimeMsGet() - totalStartMs, groupRowCount, contactEntryCount);

    fcmsGroupCallSnapshotFree(&desiredSnapshot);
    fcmsGroupCallSnapshotFree(&dbSnapshot);
    fcmsGroupCallSnapshotFree(&dbAllSnapshot);
    fcmsGroupCallSnapshotFree(&addSnapshot);
    fcmsGroupCallSnapshotFree(&updateSnapshot);
    fcmsGroupCallSnapshotFree(&deleteSnapshot);

    (void)pthread_mutex_unlock(&gFcmsGroupCallDataMutex);
    return status;
}
