/**
 * @file CameraMain.c
 * @brief vSot的视频管理模块主处理函数
 * @author Tom 2019-07-25
 */

#include "cameraApi.h"
#include "cameraConfig.h"

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configItemDefine.h"
#include "configApi.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *cameraMainName = "vsot.cameraMain";
STATIC bool_t gCameraMainInitialized = FALSE;

 status_t cameraModuleInit()
{
    int32_t cameraNums = 0;

    if (TRUE == gCameraMainInitialized)
    {
        vSotDebug(cameraMainName, "cameraMain already init!\n");
        return OK;
    }

    cameraNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CAMERA_NUMS);
    if (0 > cameraNums)
    {
        vSotInfo(cameraMainName, "camera number get error!\n");
        return OK;
    }
    else if (0 == cameraNums)
    {
        vSotInfo(cameraMainName, "no camera !\n");
        return OK;
    }
    else if (CAMERA_NUMS_MAX < cameraNums)
    {
        vSotInfo(cameraMainName, "camera number too much!, [%d]\n", cameraNums);
        cameraNums = CAMERA_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    cameraConfigModuleInit(cameraNums);

    gCameraMainInitialized = TRUE;
    vSotDebug(cameraMainName, "cameraMain init finished! cameraNums=[%d]!\n", cameraNums);

    return OK;

}

 /**
  * @brief cameraMain模块的取消初始化函数
  * @param void
  * @param OK/ERROR
  */
 status_t cameraModuleUnInit()
{
    if (FALSE == gCameraMainInitialized)
    {
        vSotDebug(cameraMainName, "cameraMain already uninit!\n");
        return OK;
    }

    cameraConfigModuleUninit();

    gCameraMainInitialized = FALSE;
    vSotDebug(cameraMainName, "cameraMain uninit finished!\n");

    return OK;
}
