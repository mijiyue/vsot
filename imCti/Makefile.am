lib_LIBRARIES = libvsot_imcti.a
libvsot_imcti_a_SOURCES = src/imCtiMain.c \
                          src/imCtiConfig.c \
                          src/imCtiActionUrl.c \
                          src/imCtiActiveUri.c \
                          src/imCtiEventListener.c

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/curl 


SUBDIRS =include