lib_LIBRARIES = libvsot_networkgroup.a
libvsot_networkgroup_a_SOURCES = src/networkGroupConfig.c \
                                   src/networkGroupMain.c

include $(top_srcdir)/common.mk

DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/networkGroup/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include

SUBDIRS = include
