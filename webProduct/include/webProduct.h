#ifndef _WEB_PRODUCT_H_
#define _WEB_PRODUCT_H_

#ifdef __cplusplus
extern "C" {
#endif


status_t webProductHttpInit();

typedef int (*takePhotoProcessCb)(void);
typedef int (*loadPhotoDataCb)(void ** photoData);
typedef void (*takePhotoDataLockCb)();
typedef void (*takePhotoDataUnlockCb)();

typedef struct
{
    takePhotoProcessCb f_takePhoto;
    loadPhotoDataCb f_loadPhoto;
    takePhotoDataLockCb f_takePhotoLock;
    takePhotoDataUnlockCb f_takePhotoUnlock;
} takePhotoFunc_t;

typedef enum
{
    EGS_FP_ERROR_COMMON  = -1,
    EGS_FP_ERROR_NO_FACE = -2,
} EgsFacePhotoError_e;


void webProductTakePhotoCbRegister(takePhotoFunc_t * funcs);

#ifdef __cplusplus
}
#endif

#endif


