lib_LIBRARIES = libvsot_device.a
libvsot_device_a_SOURCES = src/imDeviceInput.c \
                           src/imDeviceOutput.c \
                           src/imDeviceTamper.c \
                           src/imDeviceNoiseAlarm.c \
                           src/imDeviceKeyword.c \
                           src/imDeviceMain.c 

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 

SUBDIRS=include