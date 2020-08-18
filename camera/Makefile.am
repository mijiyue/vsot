lib_LIBRARIES = libvsot_camera.a
libvsot_camera_a_SOURCES = src/cameraMain.c \
                           src/cameraConfig.c \
                           src/cameraUtils.c \
                           src/onvifServer.c \
                           src/rtspServer.c \
                           src/cameraCapture.c 

AM_CPPFLAGS = -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/platform/linux/$(CHIP)/include \
              -I$(top_srcdir)/external/linux/$(CHIP)/include
              

SUBDIRS=include