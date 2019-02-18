noinst_LIBRARIES = libtest_security.a
libtest_security_a_SOURCES=$(top_srcdir)/security/input/inputConfig.c \
                           $(top_srcdir)/security/input/inputMain.c \
                           $(top_srcdir)/security/output/outputConfig.c \
                           $(top_srcdir)/security/output/outputMain.c \
                           $(top_srcdir)/security/tamper/tamperMain.c \
                           $(top_srcdir)/security/tamper/tamperConfig.c \
                           $(top_srcdir)/security/src/securityConfig.c \
                           $(top_srcdir)/security/src/securityMain.c


DEFS+=-D__LINUX_OS__ 
DEFS+=-DPLATFORM_UNIT_TEST_VERSION 

AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/platform/linux/x86/include 