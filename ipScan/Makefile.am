lib_LIBRARIES = libvsot_ipscan.a
libvsot_ipscan_a_SOURCES = src/ipScanMain.c \
                           src/ipFrpcMain.c 

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/ipScan/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/$(CHIP)/include

SUBDIRS =include