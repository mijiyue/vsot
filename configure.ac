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

AC_ARG_ENABLE([fh8632],
[  --enable-fh8632    Build fh8632],
[case "${enableval}" in
  yes) fh8632=true ;;
  no)  fh8632=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-fh8632]) ;;
esac],[fh8632=false])
AM_CONDITIONAL([FH8632], [test x$fh8632 = xtrue])

AC_ARG_ENABLE([fh8852],
[  --enable-fh8852    Build fh8852],
[case "${enableval}" in
  yes) fh8852=true ;;
  no)  fh8852=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-fh8852]) ;;
esac],[fh8852=false])
AM_CONDITIONAL([FH8852], [test x$fh8852 = xtrue])

AC_ARG_ENABLE([ssc325],
[  --enable-ssc325    Build ssc325],
[case "${enableval}" in
  yes) ssc325=true ;;
  no)  ssc325=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssc325]) ;;
esac],[ssc325=false])
AM_CONDITIONAL([SSC325], [test x$ssc325 = xtrue])

AC_ARG_ENABLE([ssd20x],
[  --enable-ssd20x    Build ssd20x],
[case "${enableval}" in
  yes) ssd20x=true ;;
  no)  ssd20x=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssd20x]) ;;
esac],[ssd20x=false])
AM_CONDITIONAL([SSD20X], [test x$ssd20x = xtrue])

AC_ARG_ENABLE([asr7205],
[  --enable-asr7205    Build asr7205],
[case "${enableval}" in
  yes) asr7205=true ;;
  no)  asr7205=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-asr7205]) ;;
esac],[asr7205=false])
AM_CONDITIONAL([ASR7205], [test x$asr7205 = xtrue])

AC_ARG_ENABLE([ssd21x_glibc],
[  --enable-ssd21x_glibc    Build ssd21x_glibc],
[case "${enableval}" in
  yes) ssd21x_glibc=true ;;
  no)  ssd21x_glibc=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssd21x_glibc]) ;;
esac],[ssd21x_glibc=false])
AM_CONDITIONAL([SSD21X_GLIBC], [test x$ssd21x_glibc = xtrue])

AC_ARG_ENABLE([ssd21x_uclibc],
[  --enable-ssd21x_uclibc    Build ssd21x_uclibc],
[case "${enableval}" in
  yes) ssd21x_uclibc=true ;;
  no)  ssd21x_uclibc=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssd21x_uclibc]) ;;
esac],[ssd21x_uclibc=false])
AM_CONDITIONAL([SSD21X_UCLIBC], [test x$ssd21x_uclibc = xtrue])

AC_ARG_ENABLE([rv1109],
[  --enable-rv1109    Build rv1109],
[case "${enableval}" in
  yes) rv1109=true ;;
  no)  rv1109=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-rv1109]) ;;
esac],[rv1109=false])
AM_CONDITIONAL([RV1109], [test x$rv1109 = xtrue])

AC_ARG_ENABLE([rk3506],
[  --enable-rk3506    Build rk3506],
[case "${enableval}" in
  yes) rk3506=true ;;
  no)  rk3506=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-rk3506]) ;;
esac],[rk3506=false])
AM_CONDITIONAL([RK3506], [test x$rk3506 = xtrue])

AC_ARG_ENABLE([ssd20x_Platform4],
[  --enable-ssd20x_Platform4    Build ssd20x_Platform4],
[case "${enableval}" in
  yes) ssd20x_Platform4=true ;;
  no)  ssd20x_Platform4=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssd20x_Platform4]) ;;
esac],[ssd20x_Platform4=false])
AM_CONDITIONAL([SSD20X_PLATFORM4], [test x$ssd20x_Platform4 = xtrue])

AC_ARG_ENABLE([ssc377d],
[  --enable-ssc377d    Build ssc377d],
[case "${enableval}" in
  yes) ssc377d=true ;;
  no)  ssc377d=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-ssc377d]) ;;
esac],[ssc377d=false])
AM_CONDITIONAL([SSC377D], [test x$ssc377d = xtrue])

if test "x$fh8632" = "xtrue"; then
    CHIP=fh8632
elif test "x$fh8852" = "xtrue"; then
    CHIP=fh8852
elif test "x$ssc325" = "xtrue"; then
    CHIP=ssc325
elif test "x$ssd20x" = "xtrue"; then
    CHIP=ssd20x
elif test "x$asr7205" = "xtrue"; then
    CHIP=asr7205
elif test "x$ssd21x_uclibc" = "xtrue"; then
    CHIP=ssd21x_uclibc
elif test "x$ssd21x_glibc" = "xtrue"; then
    CHIP=ssd21x_glibc
elif test "x$rv1109" = "xtrue"; then
    CHIP=rv1109
elif test "x$rk3506" = "xtrue"; then
    CHIP=rk3506
elif test "x$ssd20x_Platform4" = "xtrue"; then
    CHIP=ssd20x_Platform4
elif test "x$ssc377d" = "xtrue"; then
    CHIP=ssc377d
else
    CHIP=x86
fi

AC_SUBST([CHIP])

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
                 backlight/Makefile
                 backlight/include/Makefile
                 sysInfo/Makefile
                 sysInfo/include/Makefile
                 imDevice/Makefile
                 imDevice/include/Makefile
                 imCti/Makefile
                 imCti/include/Makefile
                 security/Makefile
                 security/include/Makefile
                 intelligentVolume/Makefile
                 intelligentVolume/include/Makefile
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
                 mqtt/Makefile
                 mqtt/include/Makefile
                 fvFcms/Makefile
                 fvFcms/include/Makefile
                 onvif/Makefile
                 onvif/include/Makefile
                 camera/Makefile
                 camera/include/Makefile
                 webProduct/Makefile
                 webProduct/include/Makefile
                 platformAccess/Makefile
                 platformAccess/include/Makefile
                 fvRinoLink/Makefile
                 fvRinoLink/include/Makefile
                 fvFcmsPnp/Makefile
                 fvFcmsPnp/include/Makefile
                 broadcast/Makefile
                 broadcast/include/Makefile
                 rtspServer/Makefile
                 rtspServer/include/Makefile
                 serial/Makefile
                 serial/include/Makefile
                 lc/Makefile
                 lc/include/Makefile
                 automated/Makefile
                 automated/include/Makefile
                 avRecord/Makefile
                 avRecord/include/Makefile
                 networkGroup/Makefile
                 networkGroup/include/Makefile
                 test/Makefile
                 test/demo/Makefile])
AC_OUTPUT
