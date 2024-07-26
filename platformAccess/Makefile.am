lib_LIBRARIES = libvsot_platformaccess.a
libvsot_platformaccess_a_SOURCES = src/platformAccessConfig.c

AM_CPPFLAGS = -I$(top_srcdir)/platformAccess/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include

SUBDIRS =include
include $(top_srcdir)/common.mk