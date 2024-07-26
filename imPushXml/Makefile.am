lib_LIBRARIES = libvsot_impushxml.a
libvsot_impushxml_a_SOURCES = src/imPushXmlMain.c \
                              src/imHttpApiAdapter.c \
                              src/imHttpApiConfig.c  

include $(top_srcdir)/common.mk

AM_CPPFLAGS = -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
			  -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/platformAccess/include

SUBDIRS =include
