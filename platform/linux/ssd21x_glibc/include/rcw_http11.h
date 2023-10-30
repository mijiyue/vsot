/*  
 *  rcw_http11.h
 *
 *  This is a part of the OpenControl SDK source code library. 
 *
 *  Copyright (C) 1998 Rapid Logic, Inc.
 *  All rights reserved.
 *
 */

/*----------------------------------------------------------------------
 *
 * NAME CHANGE NOTICE:
 *
 * On May 11th, 1999, Rapid Logic changed its corporate naming scheme.
 * The changes are as follows:
 *
 *      OLD NAME                        NEW NAME
 *
 *      OpenControl                     RapidControl
 *      WebControl                      RapidControl for Web
 *      JavaControl                     RapidControl for Applets
 *      MIBway                          MIBway for RapidControl
 *
 *      OpenControl Backplane (OCB)     RapidControl Backplane (RCB)
 *      OpenControl Protocol (OCP)      RapidControl Protocol (RCP)
 *      MagicMarkup                     RapidMark
 *
 * The source code portion of our product family -- of which this file 
 * is a member -- will fully reflect this new naming scheme in an upcoming
 * release.
 *
 *
 * RapidControl, RapidControl for Web, RapidControl Backplane,
 * RapidControl for Applets, MIBway, RapidControl Protocol, and
 * RapidMark are trademarks of Rapid Logic, Inc.  All rights reserved.
 *
 */
/*
$History  $


*/

#ifndef __HTTP11_HEADER__
#define __HTTP11_HEADER__

#ifdef __WEBCONTROL_BLADE_ENABLED__

#ifdef __HTTP11_ENABLED__

/* prototypes */
extern RLSTATUS HTTP11_RESP_Main (OS_SPECIFIC_SOCKET_HANDLE sock, environment *p_envVar);
extern RLSTATUS HTTP11_RESP_PrepConnection
                                 (OS_SPECIFIC_SOCKET_HANDLE sock, environment *p_envVar);
extern RLSTATUS HTTP11_RESP_SendResource
                                 (OS_SPECIFIC_SOCKET_HANDLE sock, 
                                  environment *p_envVar, char *Resource);
extern RLSTATUS HTTP11_Init      ( void );
extern RLSTATUS HTTP11_RESP_SendMessage
                                 (OS_SPECIFIC_SOCKET_HANDLE sock, 
                                  environment *p_envVar, char *pMessage, Length messageLen);
void HTTP11_RESP_SendMsgHdr(OS_SPECIFIC_SOCKET_HANDLE sock,
                       sbyte *pResponseLine,  sbyte *pContentType,
                       sbyte *pContentLength, sbyte *pExtra);
void
HTTP11_RESP_SendMsgBody(OS_SPECIFIC_SOCKET_HANDLE sock, sbyte *pBody, Length len);

int getLoginFlag();
void setLoginFlag(int flag);

#endif /* __HTTP11_ENABLED__ */

#endif /* __WEBCONTROL_BLADE_ENABLED__ */

#endif /* __HTTP11_HEADER__ */
