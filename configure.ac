#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.65])
#AC_INIT([FULL-PACKAGE-NAME], [VERSION], [BUG-REPORT-ADDRESS])
AC_INIT([vsot], [0.0.1], [fanvil@fanvil.com])
AM_INIT_AUTOMAKE([-Wall foreign subdir-objects])
AC_CONFIG_SRCDIR([test/demo/main.c])
AC_CONFIG_HEADERS([config.h])

AC_CONFIG_MACRO_DIRS([m4])
#AC_PROG_RANLIB
m4_ifdef([AM_PROG_AR], [AM_PROG_AR])
AM_PROG_AR
LT_INIT([disable-static])
AC_PROG_LIBTOOL
AC_ARG_ENABLE([embed],
[  --enable-embed    Turn on debugging],
[case "${enableval}" in
  yes) embed=true ;;
  no)  embed=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-embed]) ;;
esac],[embed=false])
AM_CONDITIONAL([EMBED], [test x$embed = xtrue])

AC_ARG_ENABLE([armv2],
[  --enable-armv2    Turn on debugging],
[case "${enableval}" in
  yes) armv2=true ;;
  no)  armv2=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-armv2]) ;;
esac],[armv2=false])
AM_CONDITIONAL([ARMV2], [test x$armv2 = xtrue])

AC_ARG_ENABLE([ssc325],
[  --enable-ssc325    Turn on debugging],
[case "${enableval}" in
  yes) ssc325=true ;;
  no)  ssc325=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssc325]) ;;
esac],[ssc325=false])
AM_CONDITIONAL([SSC325], [test x$ssc325 = xtrue])

# Checks for programs.
AC_PROG_AWK
AC_PROG_CC

# Checks for libraries.

# Checks for header files.

# Checks for typedefs, structures, and compiler characteristics.

# Checks for library functions.

AC_CONFIG_FILES([Makefile
                 base/Makefile
                 base/include/Makefile
                 nm/Makefile
                 imCore/Makefile
                 imCore/include/Makefile
                 sysInfo/Makefile
                 sysInfo/include/Makefile
                 imDevice/Makefile
                 imDevice/include/Makefile
                 imCti/Makefile
                 imCti/include/Makefile
                 security/Makefile
                 security/include/Makefile
                 imNcInstance/Makefile
                 imNcInstance/include/Makefile
                 imPushXml/Makefile
                 imPushXml/include/Makefile
                 web/Makefile
                 web/include/Makefile
                 ipScan/Makefile
                 ipScan/include/Makefile
                 egs/Makefile
                 egs/include/Makefile
                 onvif/Makefile
                 camera/Makefile
                 camera/include/Makefile
                 test/Makefile
                 test/demo/Makefile])
AC_OUTPUT
