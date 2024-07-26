lib_LIBRARIES = libvsot_backlight.a
libvsot_backlight_a_SOURCES = src/backlightMain.c \
                              src/uiConfig.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/backlight/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include
SUBDIRS=include
