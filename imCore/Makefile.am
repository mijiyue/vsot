lib_LIBRARIES = libvsot_imcore.a
libvsot_imcore_a_SOURCES = src/imAppMain.c \
                           src/imCallMain.c \
                           src/imCmdMain.c \
                           src/imCoreMain.c \
                           src/imRingMain.c \
                           src/imAgingTest.c \
                           src/imCallConfig.c \
                           led/ledDsskey.c \
                           led/ledMain.c \
                           led/ledConfig.c \
                           tone/toneMain.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCore/include/config \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/backlight/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include


SUBDIRS=include
