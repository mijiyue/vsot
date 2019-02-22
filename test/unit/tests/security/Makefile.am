noinst_LIBRARIES = libsecuritytest.a
libsecuritytest_a_SOURCES = $(top_srcdir)/test/unit/tests/security/securityInputTest.c \
                            $(top_srcdir)/test/unit/tests/security/securityOutputTest.c \
                            $(top_srcdir)/test/unit/tests/security/securityTamperTest.c \
                            $(top_srcdir)/test/unit/tests/security/securityAction.c \
                            $(top_srcdir)/test/unit/tests/security/securityMainTest.c

AM_CPPFLAGS = -I$(top_srcdir)/test/unit/include/CUnit \
              -I$(top_srcdir)/base/include \
              -I$(top_srcdir)/security/include \
              -I$(top_srcdir)/security/include/config \
              -I$(top_srcdir)/imCti/include \
              -I$(top_srcdir)/imDevice/include \
              -I$(top_srcdir)/platform/linux/x86/include \
              -I$(top_srcdir)/test/unit/tests/security 

DEFS+=-D__LINUX_OS__ \
      -DPLATFORM_UNIT_TEST_VERSION 

SUBDIRS = lib