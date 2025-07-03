lib_LIBRARIES = libvsot_security.a
libvsot_security_a_SOURCES = input/inputLogs.c \
                             input/inputConfig.c \
                             input/inputMain.c \
                             output/relayLogs.c \
                             output/outputConfig.c \
                             output/outputMain.c \
                             output/outputJSON.c \
                             tamper/tamperLogs.c \
                             tamper/tamperMain.c \
                             tamper/tamperConfig.c \
                             noise/noiseConfig.c \
                             noise/noiseMain.c \
                             aiDetect/aiDetectConfig.c \
                             aiDetect/aiDetectMain.c \
                             keyword/keywordLogsDb.c \
                             keyword/keywordConfig.c \
                             keyword/keywordMain.c \
                             src/securityConfig.c \
                             src/securityMain.c \
                             duressAlarm/duressAlarmConfig.c \
                             duressAlarm/duressAlarmMain.c \
                             inputModule/inputModuleConfig.c \
                             inputModule/inputModuleMain.c


DEFS+=-DMMI_CONFIG
include $(top_srcdir)/common.mk


AM_CPPFLAGS = -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/mqtt/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include \
              -I$(top_srcdir)/platform/$(CHIP)/include 

SUBDIRS =include