lib_LIBRARIES = libweb.a
libweb_a_SOURCES = src/webProduct.c

DEFS += -D__LINUX_OS__ 
include $(top_srcdir)/common.mk
DEFS += -DLIB_V2LIN

AM_CPPFLAGS = -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/lc/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/webProduct/include \
              -I$(top_srcdir)/platform/$(CHIP)/include


SUBDIRS=include
