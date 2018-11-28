#ifndef PUSH_XML_API_H
#define PUSH_XML_API_H

#ifdef  __cplusplus
extern "C" {
#endif


#define  XML_SCREEN_None      0
#define  XML_SCREEN_CiscoIPPhoneMenu       1
#define  XML_SCREEN_CiscoIPPhoneText         2 
#define  XML_SCREEN_CiscoIPPhoneInput       3
#define  XML_SCREEN_CiscoIPPhoneDirectory        4
#define  XML_SCREEN_CiscoIPPhoneImage      5
#define  XML_SCREEN_CiscoIPPhoneIconMenu  6
#define  XML_SCREEN_CiscoIPPhoneImageFile 7
#define  XML_SCREEN_CiscoIPPhoneIconFileMenu 8
#define  XML_SCREEN_CiscoIPPhoneExecute 9
#define  XML_SCREEN_CiscoIPPhoneDirectoryEntry        10
#define  XML_SCREEN_NUM  11
#define  XML_SCREEN_CiscoIPPhoneConfig         12 


#define MAX_XML_SOFTKEY  32
#define MAX_XML_IMAGE  32
#define MAX_XML_EXECUTION 32

#define XML_PROVIDER_NAME_LENGTH    20

#define ELEMENT_Execute      "ExecuteItem"
#define ELEMENT_Title        "Title"
#define ELEMENT_Item         "Item"

#define XML_IP_PHONE_CONFIG  "Configuration"

typedef struct xml_soft_key
{
    int pos;
    char  display[20];
    char  pressActionUrl[80];
    char  releaseActionUrl[80];
	
}XML_SOFT_KEY;

typedef struct xml_image
{
   int width;
   int height;
   int depth;   /* depth 为0，表示data 里放的是一个文件URL  */
   unsigned char *data;
   int length;   /* 如果是文件，那LENGTH 用来表示文件图象格式，比如JPEG,PNG等 */

}XML_IMAGE;

typedef struct xml_execution
{
	int priority;
	char url[64];
	
} XML_EXECUTION;

typedef struct  xml_Description
{
    int   xmlScreenType;
    char   xmlScreenPath[80];
    char   xmlScreenUrl[128];	
    char xmlScreenTitle[80];
    char xmlScreenPrompt[80];
    int    xmlScreenContentHandle;
    int    xmlScreenContentType;	
    int    xmlScreenSoftKeyNums;	
    XML_SOFT_KEY   xmlScreenSoftKey[MAX_XML_SOFTKEY];
    int    xmlScreenImageNums;
    int    xmlScreenImageIndex[MAX_XML_IMAGE];
    int    xmlScreenImageX[MAX_XML_IMAGE];
    int    xmlScreenImageY[MAX_XML_IMAGE];	
    XML_IMAGE  	xmlScreenImage[MAX_XML_IMAGE];
    int    xmlScreenExecutionNums;
    XML_EXECUTION  xmlExecution[MAX_XML_EXECUTION];
    int    xmlScreenExitOwn;
/* internal */
    FUNCPTR xmlScreenElementSetFunc[10];
    int           elementFuncIndex;
    FUNCPTR xmlScreenDataSetFunc;
    int xmlScreenDataSetParam;
    char  elementFullName[800];	
    int     elementLen;	
    int     isBeep;	
    struct  xml_Description *prev;	
}XML_DESCRIPTION;

void xmlDataFree(XML_DESCRIPTION *xmlData);

int xmlIsValidElement(char *element, char *elementType);



#ifdef  __cplusplus
}
#endif

#endif /* PUSH_XML_API_H */
