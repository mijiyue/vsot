lib_LIBRARIES = libvsot_fcmsPnp.a
libvsot_fcmsPnp_a_SOURCES =  src/fcmsPnpMain.c \
                                src/fcmsPnpFddp.c \
                                src/fcmsPnpDb.c \
                                src/fcmsPnpMsgIdList.c \
                                src/fcmsGroupCall.c \
                                src/fcmsGroupCallDbSync.c \
                                src/fcmsGroupCallMqtt.c

include $(top_srcdir)/common.mk

# fcmsGroupCall.c 使用 pthread_mutex_*；编译带 -pthread，最终链接主程序时也需 -pthread（与 test/demo 等一致）
AM_CFLAGS = -pthread

AM_CPPFLAGS = -I$(top_srcdir)/fvFcmsPnp/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/lc/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/camera/local/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include  \
              -I$(top_srcdir)/mqtt/include 


SUBDIRS=include