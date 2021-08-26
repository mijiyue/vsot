#ifndef _WEB_PRODUCT_H_
#define _WEB_PRODUCT_H_

#ifdef __cplusplus
extern "C" {
#endif


status_t webProductHttpInit();

typedef int (*takePhotoProcessCb)(void);
typedef int (*loadPhotoDataCb)(void ** photoData);

typedef struct
{
    takePhotoProcessCb f_takePhoto;
    loadPhotoDataCb f_loadPhoto;
} takePhotoFunc_t;

void webProductTakePhotoCbRegister(takePhotoFunc_t * funcs);

#ifdef __cplusplus
}
#endif

#endif


