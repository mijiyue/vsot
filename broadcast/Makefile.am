lib_LIBRARIES = libvsot_broadcast.a
libvsot_broadcast_a_SOURCES = src/bcastMain.c \
                        src/bcastCommand.c \
                        src/bcastConfig.c \
                        src/bcastDestination.c \
                        src/bcastLinein.c \
                        src/bcastSchedule.c \
                        src/bcastSip.c \
                        src/bcastKey.c \
                        src/bcastWeb.c 
						
DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
DEFS+=-DMMI_CONFIG
DEFS+=-D__RLI_SSL_ENABLED__
DEFS+=-DIPTABLES_ACCESS
DEFS+=-DWEBSOCKET_SUPPORT
DEFS+=-DWEBSOCKET_TEST
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/broadcast/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 
SUBDIRS =include