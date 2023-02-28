/**
*
*
**/
#include "coreBaseTypes.h"


typedef enum sdevDbColumnVauleType{
    STORAGE_DB_COLUMN_VAL_CHAR,
    STORAGE_DB_COLUMN_VAL_INT16,
    STORAGE_DB_COLUMN_VAL_INT32,
    STORAGE_DB_COLUMN_VAL_INVALID,
}sdevDbColumnVauleType_e;


status_t sdevDbCreate(const char *sdevName, void *param);
status_t sdevDbDestroy(const char *sDevName);
status_t sdevDbColumnAdd(const char *sDevName, const char *columnName, sdevDbColumnVauleType_e columeType);
status_t sdevDbColumnDelete(const char *sDevName, const char *columnName);

status_t sdevDbColumnAddChar(const char *sDevName, const char *columnName);

