lib_LIBRARIES = libvsot_camera.a

if SSD20X
libvsot_camera_a_SOURCES =src/cameraMain.c \
                           src/cameraConfig.c \
                           src/cameraUtils.c \
                           src/onvifServer.c \
                           src/rtspServer.c \
                           src/cameraCapture.c \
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
                           src/cameraCapture.c \
			   src/ipc.c
endif

AM_CPPFLAGS = -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/camera/local/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include
              

SUBDIRS=include
