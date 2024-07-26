lib_LIBRARIES = libvsot_imnc.a
libvsot_imnc_a_SOURCES = src/imNcInstanceMain.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/imNcInstance/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include

SUBDIRS =include