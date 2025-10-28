lib_LIBRARIES = libvsot_liftcontrol.a
libvsot_liftcontrol_a_SOURCES = src/lcMain.c \
                                src/lcConfig.c\
                                src/lcWeb.c
                        


include $(top_srcdir)/common.mk


DEFS+=-D__POSIX_OS__


AM_CPPFLAGS = -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/lc/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 

SUBDIRS =include