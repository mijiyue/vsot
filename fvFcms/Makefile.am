lib_LIBRARIES = libvsot_fvFcms.a
libvsot_fvFcms_a_SOURCES =  src/fcmsDeviceMain.c 

DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/fvFcms/include \
              -I$(top_srcdir)/fvRinoLink/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/mqtt/include/common \
              -I$(top_srcdir)/mqtt/include/mqtt \
              -I$(top_srcdir)/mqtt/include/network \
              -I$(top_srcdir)/mqtt/include/platform/linux \
              -I$(top_srcdir)/fvFcmsPnp/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include
              
SUBDIRS=include