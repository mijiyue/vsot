lib_LIBRARIES = libvsot_rtsp.a
libvsot_rtsp_a_SOURCES = src/rtspGetInfo.c \
                        src/rtspMain.c \
                        src/rtspRecvMsg.c \
                        src/rtspConfig.c \
                        src/rtspSendMsg.c \
                        src/rtspServer.c \
                        src/rtspServerTcp.c \
                        src/rtspCall.c

libvsot_rtsp_a_CFLAGS = $(AM_CFLAGS)
lib_LTLIBRARIES=libvsot_rtsp.la
libvsot_rtsp_la_SOURCES= $(libvsot_rtsp_a_SOURCES)

DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
DEFS+=-DMMI_CONFIG
include $(top_srcdir)/common.mk
DEFS+=-DIPTABLES_ACCESS
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/rtspServer/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/curl \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/camera/include
SUBDIRS =include