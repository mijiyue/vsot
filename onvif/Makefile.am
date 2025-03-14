lib_LIBRARIES = libvsot_onvif.a
libvsot_onvif_a_SOURCES = src/dom.c \
                              src/struct_timeval.c \
                              src/mecevp.c \
                              src/smdevp.c \
                              src/soapC.c \
                              src/soapClient.c \
                              src/soapServer.c \
                              src/stdsoap2.c \
                              src/threads.c \
                              src/wsaapi.c \
                              src/wsseapi.c \
                              src/onvifClient.c \
                              src/onvifServerCtrl.c \
                              src/onvifServerSide.c \
                              src/onvifConfig.c \
                              src/onvifMain.c \
                              src/onvifServer.c \
                              src/onvifUtils.c

libvsot_onvif_a_CFLAGS = $(AM_CFLAGS)
lib_LTLIBRARIES=libvsot_onvif.la
libvsot_onvif_la_SOURCES= $(libvsot_onvif_a_SOURCES)

DEFS+=-D__LINUX_OS__
DEFS+=-UHAVE_CONFIG_H
include $(top_srcdir)/common.mk
DEFS+=-DWITH_DOM
DEFS+=-DWITH_OPENSSL
DEFS+=-DWITH_NOIDREF
DEFS+=-DWITH_NO_C_LOCALE

AM_CPPFLAGS = -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/rtspServer/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include 

SUBDIRS =include
