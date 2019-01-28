#ifndef PUSH_XML_API_H
#define PUSH_XML_API_H

#include "expat.h"  /* XML */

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
#define  XML_RESPONSE_ITEM_COMMON_LEN  256



#define ELEMENT_Execute      "ExecuteItem"
#define ELEMENT_Title        "Title"
#define ELEMENT_Item         "Item"

#define XML_IP_PHONE_CONFIG  "Configuration"
#define XML_IP_PHONE_EXECUTE "IPPhoneExecute"

typedef enum {
     XML_SET = 0, 
     XML_GET, 
     XML_DEL
}xmlCmd_e;


typedef struct  xml_Description
{
    int xmlScreenType;
    int xmlCmdType;

    /* internal */
    int    elementFuncIndex;
    FUNCPTR xmlScreenDataSetFunc;
    FUNCPTR xmlScreenDataGetFunc;
    FUNCPTR xmlScreenDataDelFunc;
    FUNCPTR xmlScreenDataExecuteFunc;
    int     isBeep;
    XML_Parser parser;
}XML_DESCRIPTION;


#ifdef  __cplusplus
}
#endif

#endif /* PUSH_XML_API_H */
