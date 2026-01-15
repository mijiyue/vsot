lib_LIBRARIES = libvsot_serial.a
libvsot_serial_a_SOURCES = src/serialConfig.c \
                           src/serialSend.c \
                           src/serialEventLister.c \
                           src/serialUtils.c \
                           src/serialReadAndWrite.c \
                           src/serialRecv.c \
                           src/serialMain.c

DEFS+=-DMMI_CONFIG
include $(top_srcdir)/common.mk


AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/serial/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 

SUBDIRS =include