lib_LIBRARIES = libvsot_avrecord.a
libvsot_avrecord_a_SOURCES = src/avRecordMain.c \
                            src/avRecordConfig.c \
                            src/avRecordUtils.c \
                            src/avRecordSend.c \
                            src/avRecordSave.c \
                            src/avRecordEventListener.c 

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/avRecord/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 

SUBDIRS=include