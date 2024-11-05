lib_LIBRARIES = libvsot_camera.a

if SSD20X
libvsot_camera_a_SOURCES =src/cameraMain.c \
                           src/cameraConfig.c \
                           src/cameraUtils.c \
                           src/onvifServer.c \
                           src/rtspServer.c \
                           src/vRtspClient.c \
                           src/cameraCapture.c \
                           src/cameraWeb.c \
                           src/cameraAgingTest.c \
                           local/src/ipcConfig.c \
                           local/src/ipcConfigSet_Fanvil.c \
                           local/src/ipcConfigSet_XM.c \
                           local/src/ipcJson.c \
                           local/src/ipcMsgCenter.c \
                           local/src/ipcMsgHandler_Fanvil.c \
                           local/src/ipcMsgHandler_XM.c \
                           local/src/ipcPlatform.c \
                           local/src/ipcReqHandler.c \
                           local/src/ipcUsrApi.c \
                           local/src/ipcRtspProtocol.c \
                           local/src/ipcRtspMain.c \
                           local/src/ipcMain.c
else
libvsot_camera_a_SOURCES = src/cameraMain.c \
                           src/cameraConfig.c \
                           src/cameraUtils.c \
                           src/onvifServer.c \
                           src/rtspServer.c \
                           src/vRtspClient.c \
                           src/cameraCapture.c \
                           src/cameraWeb.c \
                           src/cameraAgingTest.c
endif

DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN
DEFS+=-DMMI_CONFIG
include $(top_srcdir)/common.mk
DEFS+=-D__RLI_SSL_ENABLED__
DEFS+=-DIPTABLES_ACCESS
DEFS+=-DWEBSOCKET_SUPPORT
DEFS+=-DWEBSOCKET_TEST
DEFS+=-D__POSIX_OS__

AM_CPPFLAGS = -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/camera/local/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/web/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include
              

SUBDIRS=include
