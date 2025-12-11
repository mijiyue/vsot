lib_LIBRARIES = libvsot_fvRinoLink.a
libvsot_fvRinoLink_a_SOURCES =  src/fvRinoLinkMain.c \
                                src/fvRinoLinkList.c

AM_CPPFLAGS = -I$(top_srcdir)/fvRinoLink/include \
              -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/mqtt/include/common \
              -I$(top_srcdir)/mqtt/include/mqtt \
              -I$(top_srcdir)/fvFcms/include \
              -I$(top_srcdir)/mqtt/include/network \
              -I$(top_srcdir)/mqtt/include/platform/linux \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/camera/local/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include

SUBDIRS =include