bin_PROGRAMS = VSOT
VSOT_SOURCES = main.c

if SSD20X
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/ssd20x
PLATFORM_DIR_LIB = $(top_srcdir)/platform/ssd20x
endif

if SSC325
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/ssc325
PLATFORM_DIR_LIB = $(top_srcdir)/platform/ssc325
endif

if FH8852
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/fh8852
PLATFORM_DIR_LIB = $(top_srcdir)/platform/fh8852
endif

if FH8632
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/fh8632
PLATFORM_DIR_LIB = $(top_srcdir)/platform/fh8632
endif

if ASR7205
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/asr7205
PLATFORM_DIR_LIB = $(top_srcdir)/platform/asr7205
endif

if RV1109
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/rv1109
PLATFORM_DIR_LIB = $(top_srcdir)/platform/rv1109
endif

if SSD20X_PLATFORM4
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/ssd20x_Platform4
PLATFORM_DIR_LIB = $(top_srcdir)/platform/ssd20x_Platform4
endif

VSOT_LDADD= \
               $(PLATFORM_DIR_LIB)/lib/libvcore_init.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_ate.a \
               $(top_builddir)/platformAccess/libvsot_platformaccess.a \
               $(top_builddir)/webProduct/libweb.a \
               $(top_builddir)/egs/libvsot_egs.a \
               $(top_builddir)/security/libvsot_security.a \
               $(top_builddir)/nm/libvsot_nmdev.a \
               $(top_builddir)/imCore/libvsot_imcore.a \
               $(top_builddir)/sysInfo/libvsot_sysInfo.a \
               $(top_builddir)/imCti/libvsot_imcti.a \
               $(top_builddir)/imDevice/libvsot_device.a \
               $(top_builddir)/imNcInstance/libvsot_imnc.a \
               $(top_builddir)/ipScan/libvsot_ipscan.a \
               $(top_builddir)/camera/libvsot_camera.a \
               $(top_builddir)/web/libvsot_web.a \
               $(top_builddir)/base/libvsot_utils.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_reset.a \
               $(PLATFORM_DIR_LIB)/lib/libmmi.a \
               $(PLATFORM_DIR_LIB)/lib/librtsp.a \
               $(PLATFORM_DIR_LIB)/lib/libipcameramma.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_ipcamera.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_rtspclient.a \
               $(PLATFORM_DIR_LIB)/lib/libuaCstaAdaptor.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_app.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_pfm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_ca.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_vqm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_dsskeyManager.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_dsskey.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_cti.a \
               $(PLATFORM_DIR_LIB)/lib/libpui.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_vqm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_cfm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_cm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_vcc.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_am.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_tm.a \
               $(PLATFORM_DIR_LIB)/lib/libtr069Manager.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_tr069.a \
               $(PLATFORM_DIR_LIB)/lib/libsip.a \
               $(PLATFORM_DIR_LIB)/lib/libsiphotspot.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_pm.a \
               $(PLATFORM_DIR_LIB)/lib/libmmdummydev.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_mm.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_mm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_rps.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_ap.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_ota.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_mt.a \
               $(top_builddir)/imPushXml/libvsot_impushxml.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_firmwareCheck.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_curlclient.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_curlservice.a \
               $(top_builddir)/onvif/libvsot_onvif.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_dm.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_copyright.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_prop.a \
               $(PLATFORM_DIR_LIB)/lib/libmcast.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_config.a \
               $(PLATFORM_DIR_LIB)/lib/libsdev.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_vrpc.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_vbus.a \
               $(PLATFORM_DIR_LIB)/lib/libnmdev.a \
               $(PLATFORM_DIR_LIB)/lib/libnmdevutils.a \
               $(PLATFORM_DIR_LIB)/lib/libarping.a \
               $(PLATFORM_DIR_LIB)/lib/libdhcp.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_uacsta.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_ncinstance.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_pushXmlManager.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_pushXml.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_vshell.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_nc.a \
               $(PLATFORM_DIR_LIB)/lib/libromfs.a \
               $(PLATFORM_DIR_LIB)/lib/librecordadaptor.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_record.a \
               $(PLATFORM_DIR_LIB)/lib/libcertmanager.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_storage.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_reboot.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_stun.a \
               $(PLATFORM_DIR_LIB)/lib/libvcore_log.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_ate.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_utils.a \
               $(EXTERNAL_DIR_LIB)/lib/libcurl.a \
               $(EXTERNAL_DIR_LIB)/lib/libssl.a \
               $(EXTERNAL_DIR_LIB)/lib/libcrypto.a \
               $(EXTERNAL_DIR_LIB)/lib/libz.a \
               $(EXTERNAL_DIR_LIB)/lib/libexpat.a \
               $(EXTERNAL_DIR_LIB)/lib/libsqlite3.a \
               $(EXTERNAL_DIR_LIB)/lib/libLiveRtspServer.a \
               $(EXTERNAL_DIR_LIB)/lib/libliveMedia.a \
               $(EXTERNAL_DIR_LIB)/lib/libgroupsock.a \
               $(EXTERNAL_DIR_LIB)/lib/libBasicUsageEnvironment.a \
               $(EXTERNAL_DIR_LIB)/lib/libUsageEnvironment.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_v2linmain.a \
               $(PLATFORM_DIR_LIB)/lib/libplatform_v2lin.a 



DEFS+=-D__LINUX_OS__
DEFS+=-DLIB_V2LIN

LIBS=-lpthread -lrt -lm -ldl -lresolv -lstdc++ -fPIC


AM_CPPFLAGS = -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/imCore/include \
              -I$(top_srcdir)/sysInfo/include \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/ipScan/include \
              -I$(top_srcdir)/camera/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/platformAccess/include \
              -I$(top_srcdir)/webProduct/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imNcInstance/include \
              -I$(top_srcdir)/imPushXml/include \
              -I$(top_srcdir)/onvif/include \
              -I$(top_srcdir)/egs/include \
              -I$(top_srcdir)/platform/$(CHIP)/include \
              -I$(top_srcdir)/web/include \
              -I$(EXTERNAL_DIR_LIB)/include 

nobase_dist_pkgdata_DATA= main.c \
                          readme.txt
