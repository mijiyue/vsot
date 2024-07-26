lib_LIBRARIES = libvsot_mqtt.a
libvsot_mqtt_a_SOURCES = src/mqttMain.c \
                        src/mqttConfig.c \
                        src/mqttFanvil.c \
                        src/mqttFanvilJson.c \
                        src/mqttMsgIdList.c \
                        src/mqttLogs.c \
                        src/mqttWeb.c 

DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
DEFS+=-DMMI_CONFIG
include $(top_srcdir)/common.mk
DEFS+=-D__RLI_SSL_ENABLED__
DEFS+=-DIPTABLES_ACCESS
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/mqtt/include/common \
              -I$(top_srcdir)/mqtt/include/mqtt \
              -I$(top_srcdir)/mqtt/include/network \
              -I$(top_srcdir)/mqtt/include/platform/linux \
              -I$(top_srcdir)/fvRinoLink/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include/curl \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include