/*  
 *  rcw_post.h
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

#ifndef __POST_HEADER__
#define __POST_HEADER__

#ifdef __WEBCONTROL_BLADE_ENABLED__
extern void rcwPostInit();

extern RLSTATUS   Post(environment *, sbyte *, Length);
extern RLSTATUS   CgiLookup(environment *p_envVar, char *pMagicMarkupToFind, char *pRetBuf, unsigned int retBufLen);
extern RLSTATUS   CgiLookupMulti(environment *p_envVar, char *pMagicMarkupToFind, 
                               char *pRetBuf, unsigned int retBufLen, 
                               char **ppStart);
extern void       EscapeCgiArgument(sbyte *pCgiString);

#endif /* __WEBCONTROL_BLADE_ENABLED__ */

#endif /* __POST_HEADER__ */
