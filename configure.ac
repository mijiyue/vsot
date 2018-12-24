#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.65])
#AC_INIT([FULL-PACKAGE-NAME], [VERSION], [BUG-REPORT-ADDRESS])
AC_INIT([vsot], [0.0.1], [fanvil@fanvil.com])
AM_INIT_AUTOMAKE([-Wall foreign])
AC_CONFIG_SRCDIR([test/demo/main.c])
AC_CONFIG_HEADERS([config.h])

AC_PROG_RANLIB
AC_ARG_ENABLE([embed],
[  --enable-embed    Turn on debugging],
[case "${enableval}" in
  yes) embed=true ;;
  no)  embed=false ;;
  *) AC_MSG_ERROR([bad value ${enableval} for --enable-embed]) ;;
esac],[embed=false])
AM_CONDITIONAL([EMBED], [test x$embed = xtrue])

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
                 imCore/Makefile
                 imCore/include/Makefile
                 sysInfo/Makefile
                 sysInfo/include/Makefile
                 imDevice/Makefile
                 imDevice/include/Makefile
                 security/Makefile
                 security/include/Makefile
                 web/Makefile
                 web/include/Makefile
                 test/Makefile
                 test/demo/Makefile
                 test/unit/Makefile
                 test/unit/tests/Makefile
                 test/unit/tests/example/Makefile
                 test/unit/tests/security/Makefile
                 test/unit/tests/security/lib/Makefile])
AC_OUTPUT
