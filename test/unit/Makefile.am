#AUTOMAKE_OPTIONS=foreign 
SUBDIRS=tests
bin_PROGRAMS=vsot_unit_test
if EMBED
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/fh8632
PLATFORM_DIR_LIB = $(top_srcdir)/platform/linux/fh8632
else
EXTERNAL_DIR_LIB = $(top_srcdir)/external/linux/x86
PLATFORM_DIR_LIB = $(top_srcdir)/platform/linux/x86
endif
vsot_unit_test_SOURCES=main.c testsAdd.c 
vsot_unit_test_LDADD=$(top_srcdir)/test/unit/lib/libcunit.a \
                     $(top_builddir)/test/unit/tests/security/libsecuritytest.a \
                     $(top_builddir)/test/unit/tests/security/lib/libtest_security.a \
                     $(top_builddir)/test/unit/tests/example/libexampletest.a \
                     $(top_builddir)/imCore/libvsot_imcore.a \
                     $(top_builddir)/sysInfo/libvsot_sysInfo.a \
                     $(top_builddir)/imCti/libvsot_imcti.a \
                     $(top_builddir)/imDevice/libvsot_device.a \
                     $(top_builddir)/base/libvsot_utils.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_utils.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_pfm.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_ca.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_dsskey.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_cti.a \
                     $(PLATFORM_DIR_LIB)/lib/libpui.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_cm.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_vcc.a \
                     $(PLATFORM_DIR_LIB)/lib/libtr069Manager.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_tr069.a \
                     $(PLATFORM_DIR_LIB)/lib/libsip.a \
                     $(PLATFORM_DIR_LIB)/lib/libsiphotspot.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_pm.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_dm.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_prop.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_config.a \
                     $(PLATFORM_DIR_LIB)/lib/libsdev.a \
                     $(PLATFORM_DIR_LIB)/lib/libnmdev.a \
                     $(PLATFORM_DIR_LIB)/lib/libnmdevutils.a \
                     $(PLATFORM_DIR_LIB)/lib/libdhcp.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_ncinstance.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_nc.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_storage.a \
                     $(PLATFORM_DIR_LIB)/lib/libvcore_log.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_utils.a \
                     $(EXTERNAL_DIR_LIB)/lib/libldapsearch.a \
                     $(EXTERNAL_DIR_LIB)/lib/libldap.a \
                     $(EXTERNAL_DIR_LIB)/lib/liblber.a \
                     $(EXTERNAL_DIR_LIB)/lib/liblutil.a \
                     $(EXTERNAL_DIR_LIB)/lib/libsasl2.a \
                     $(EXTERNAL_DIR_LIB)/lib/libwebsockets.a \
                     $(EXTERNAL_DIR_LIB)/lib/libcurl.a \
                     $(EXTERNAL_DIR_LIB)/lib/libssl.a \
                     $(EXTERNAL_DIR_LIB)/lib/libcrypto.a \
                     $(EXTERNAL_DIR_LIB)/lib/libz.a \
                     $(EXTERNAL_DIR_LIB)/lib/libexpat.a \
                     $(EXTERNAL_DIR_LIB)/lib/libsqlite3.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_v2linmain.a \
                     $(PLATFORM_DIR_LIB)/lib/libplatform_v2lin.a 

vsot_unit_test_LDFLAGS=-D__LINUX_OS__ \
                       -DLIB_V2LIN \
                       -DPLATFORM_UNIT_TEST_VERSION 

LIBS=-lpthread -lrt -lresolv -lm -ldl


AM_CPPFLAGS = -I$(top_srcdir)/test/unit/include/CUnit \
              -I$(top_srcdir)/test/unit/tests/security \
              -I$(top_srcdir)/test/unit/tests/example \
              -I$(top_srcdir)/platform/linux/x86/include \
              -I$(EXTERNAL_DIR_LIB)/include 

