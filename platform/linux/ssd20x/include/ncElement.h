/**
 * @file ncElement.h
 * @brief nc模块节点处理api的声明
 * @author songjupo 2016-5-23
 */


#ifndef NC_ELEMENT_H
#define NC_ELEMENT_H
#include "ulist.h"
#include "nc.h"

#ifdef __cplusplus
extern "C"
{
#endif


void ncDestroyTree(ncElement_t *startElement);
ncElement_t *ncCreateElement(const char *name);
void ncDestroyElement(ncElement_t *startElement);

void ncRecursiveDestroyElement(ncElement_t *ncElement);

char *ncGetElementAttr(ncElement_t *ncElement, const char *key);
status_t ncSetElementAttr(ncElement_t *ncElement, const char *key, const char *value);
status_t ncRemoveElementAttr(ncElement_t *ncElement, char *key);

int32_t ncGetElementParamAttrNum(ncElement_t *ncElement);
int32_t ncGetElementAttrNum(ncElement_t *ncElement);

char *ncGetElementName(ncElement_t *ncElement);
status_t ncSetElementName(ncElement_t *ncElement, char *name);

char *ncGetElementValue(ncElement_t *ncElement);
status_t ncSetElementValue(ncElement_t *ncElement, char *value);

ncElement_t *ncElementAddByName(ncElement_t *parent, const char *dotName);
status_t ncElementAddChild(ncElement_t *parent, ncElement_t *child);

ncElement_t *ncSearchElement(ncElement_t *ncElement, char *dotName);
ncElement_t *ncSearchElementCaseSensitive(ncElement_t *ncElement, char *dotName, bool_t caseFlag);
typedef int (*pStrCompare_f)(const char *, const char *);

void ncComposeElementPath(ncElement_t *ncElement, ulist_t *elementList);
void ncElementShow(ncElement_t *ncElement, char *dotName, ncOutputLevel_e level);
int32_t ncGetElementAncestorPath(ncElement_t *ncElement, char *path, int32_t size);
int32_t ncGetElementDotDescription(ncElement_t *ncElement, char *path, int32_t size, ncOutputLevel_e level);

void ncElementValueTakeEffect(ncElement_t *element);
int32_t ncGetElementDeepth(ncElement_t *element);
void ncGetElementDotName(ncElement_t *element, char **buf, int32_t *size);
void ncGetElementNameFromDotName(const char *dotName, char *buf, int32_t size);

#ifdef __cplusplus
}
#endif

#endif


