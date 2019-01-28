
#ifndef ROMFS_API_H
#define ROMFS_API_H

#include <stdio.h>
#include "coreBaseTypes.h"
#include "stdio.h"

#ifdef __cplusplus
extern "C" {
#endif

void mountFlashFile(char *startAddr, int srcLength);

char *getRomFileInfo(char *fileName, int *rcFileLength);

FILE *romFsFileOpen(char *fileName);

void romFsFileTraverseDir(char *dev, char *dir, FUNCPTR processFileName);



#ifdef __cplusplus
}
#endif

#endif

