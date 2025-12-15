lib_LIBRARIES = libvsot_fcmsPnp.a
libvsot_fcmsPnp_a_SOURCES =  src/fcmsPnpMain.c \
                                src/fcmsPnpFddp.c \
                                src/fcmsPnpDb.c \
                                src/fcmsPnpMsgIdList.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/fvFcmsPnp/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/lc/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/camera/local/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 


SUBDIRS=include