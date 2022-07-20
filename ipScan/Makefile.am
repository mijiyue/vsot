lib_LIBRARIES = libvsot_ipscan.a
libvsot_ipscan_a_SOURCES = src/ipScanMain.c \
                           src/fdmpClient.c

AM_CPPFLAGS = -I$(top_srcdir)/ipScan/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include

SUBDIRS =include