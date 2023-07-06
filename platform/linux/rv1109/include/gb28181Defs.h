#ifndef H_GB28181_DEFS
#define H_GB28181_DEFS

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    GB_28181_DEV_IP_CAMERA = 0,
    GB_28181_DEV_USB_CAMERA,
    GB_28181_DEV_MIPI_CAMERA,
    GB_28181_DEV_SPEAKER,
    GB_28181_DEV_MIC,
    GB_28181_DEV_DISPLAY,

    GB_28181_DEV_MAX,
}gb28181DevType_e;

#ifdef __cplusplus
}
#endif
#endif
