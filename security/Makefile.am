lib_LIBRARIES = libvsot_security.a
libvsot_security_a_SOURCES = input/inputLogs.c \
                             input/inputConfig.c \
                             input/inputMain.c \
                             output/relayLogs.c \
                             output/outputConfig.c \
                             output/outputMain.c \
                             tamper/tamperLogs.c \
                             tamper/tamperMain.c \
                             tamper/tamperConfig.c \
                             noise/noiseConfig.c \
                             noise/noiseMain.c \
                             src/securityConfig.c \
                             src/securityMain.c 

if SSD21X_GLIBC
libvsot_security_a_SOURCES+= src/mqtt.c \
elif SSD21X_UCLIBC
libvsot_security_a_SOURCES+= src/mqtt.c
endif

DEFS+=-DMMI_CONFIG


AM_CPPFLAGS = -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include 

SUBDIRS =include