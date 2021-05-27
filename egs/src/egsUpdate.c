#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

STATIC mtUpdateResult_e cardUpdate(mtUpadateTaskContext_t *updateInfo)
{
    printf("-> %s \n", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}

STATIC mtUpdateResult_e pwdUpdate(mtUpadateTaskContext_t *updateInfo)
{
    printf("-> %s \n", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}

STATIC mtUpdateResult_e profileUpdate(mtUpadateTaskContext_t *updateInfo)
{
    printf("-> %s \n", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}

void egsUpdateRegister()
{
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "cardList.csv", cardUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "passwordList.csv", pwdUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "timeProfileList.csv", profileUpdate);
}

