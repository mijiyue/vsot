/*  
 *  rcw_response.h
 *
 *  This is a part of the OpenControl SDK source code library. 
 *
 *  Copyright (C) 1999 Rapid Logic, Inc.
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
#ifndef __RESPONSE_HEADER__
#define __RESPONSE_HEADER__

#ifdef __WEBCONTROL_BLADE_ENABLED__

/* prototypes */
extern RLSTATUS RESPONSE_Main        (OS_SPECIFIC_SOCKET_HANDLE sock, 
                                     struct environment *p_envVar);

extern RLSTATUS RESPONSE_SendResource(OS_SPECIFIC_SOCKET_HANDLE sock, 
                                     struct environment *p_envVar, char *Resource);

extern RLSTATUS RESPONSE_SendMessage(OS_SPECIFIC_SOCKET_HANDLE sock, 
                                      environment *p_envVar, char *pMessage,
                                      Length messageLen);

extern RLSTATUS RESPONSE_Write           (OS_SPECIFIC_SOCKET_HANDLE sock, sbyte *PrintStr);
extern RLSTATUS RESPONSE_WriteLn         (OS_SPECIFIC_SOCKET_HANDLE sock, sbyte *PrintStr);
extern Access   DetermineUserAuthLevel(environment *p_envVar);
extern RLSTATUS RESPONSE_WriteLn(OS_SPECIFIC_SOCKET_HANDLE sock, sbyte *PrintStr);

#endif /* __WEBCONTROL_BLADE_ENABLED__ */

#endif /* __RESPONSE_HEADER__ */
