lib_LIBRARIES = libvsot_sysInfo.a
libvsot_sysInfo_a_SOURCES = src/sysInfoConfig.c \
                            src/sysInfoStatus.c

AM_CPPFLAGS = -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/srtp2/

SUBDIRS=include
include $(top_srcdir)/common.mk