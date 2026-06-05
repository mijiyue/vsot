lib_LIBRARIES = libvsot_web.a
libvsot_web_a_SOURCES = src/webMain.c \
                        src/webInput.c \
                        src/webSecurity.c \
                        src/webTamper.c \
                        src/webNoise.c \
                        src/webDuressAlarm.c \
                        src/webOutput.c \
                        src/webActionUrl.c \
                        src/webFdms.c \
                        src/webCallConfig.c \
                        src/webFunckey.c \
                        src/webLed.c \
                        src/webSerial.c \
                        src/webHttpApi.c \
                        src/webNetworkGroup.c



DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
include $(top_srcdir)/common.mk
DEFS+=-DMMI_CONFIG
DEFS+=-D__RLI_SSL_ENABLED__
DEFS+=-DIPTABLES_ACCESS
DEFS+=-DWEBSOCKET_SUPPORT
DEFS+=-DWEBSOCKET_TEST
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/networkGroup/include \
			  -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/serial/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/rtspServer/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/curl \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/srtp2/


SUBDIRS=include
nobase_dist_pkgdata_DATA=webpage/fs/1.mmiset \
                         webpage/tools/timeZone_list.xls \
                         webpage/tools/xstr_errorlist_xst.xls \
                         webpage/tools/xstr_list_xst.xls \
                         webpage/tools/help.xlsx \
                         webpage/tools/x5str_list.xls \
                         webpage/tools/format_xst.py \
                         webpage/tools/README.txt
