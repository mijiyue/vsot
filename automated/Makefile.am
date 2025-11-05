lib_LIBRARIES = libvsot_automated.a
libvsot_automated_a_SOURCES = src/automatedMain.c \
                              src/automatedConfig.c \
                              src/automatedComm.c \
                              src/automatedEgs.c 

libvsot_automated_a_CFLAGS = $(AM_CFLAGS)
lib_LTLIBRARIES=libvsot_automated.la
libvsot_automated_la_SOURCES= $(libvsot_automated_a_SOURCES)

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/automated/include \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include 

SUBDIRS =include
