lib_LIBRARIES = libvsot_egs.a
libvsot_egs_a_SOURCES = src/egsMain.c \
                        src/egsHttpApiAdapter.c \
                        src/egsDb.c \
                        src/egsConfig.c \
                        src/egsUtils.c \
                        src/egsInform.c \
                        src/egsUpdate.c \
                        src/egsWeb.c \
                        src/egsFace.c \
                        src/egsPwd.c \
                        src/egsProfile.c \
                        src/egsPerson.c \
                        src/egsQrCode.c \
                        src/egsCard.c 

DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
DEFS+=-DMMI_CONFIG
DEFS+=-D__RLI_SSL_ENABLED__
DEFS+=-DIPTABLES_ACCESS
DEFS+=-DWEBSOCKET_SUPPORT
DEFS+=-DWEBSOCKET_TEST
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/curl \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/platformAccess/include

SUBDIRS =include
