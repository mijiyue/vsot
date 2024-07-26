lib_LIBRARIES = libvsot_utils.a
libvsot_utils_a_SOURCES = src/imUtils.c 

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include 

SUBDIRS=include