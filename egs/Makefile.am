lib_LIBRARIES = libvsot_egs.a
libvsot_egs_a_SOURCES = src/egsMain.c \
                        src/egsDb.c \
                        src/egsConfig.c \
                        src/doorLog.c \
                        src/accessPwd.c \
                        src/accessProfile.c \
                        src/accessCard.c 

AM_CPPFLAGS = -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include

SUBDIRS =include