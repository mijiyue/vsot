lib_LIBRARIES = libvsot_intelligentvolume.a
libvsot_intelligentvolume_a_SOURCES = src/intelligentVolumeConfig.c \
                                       src/intelligentVolumeMain.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/intelligentVolume/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include

SUBDIRS = include
