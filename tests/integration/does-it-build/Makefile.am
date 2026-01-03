#  Tests   -- A test infrastructure for backwards-compatible testing
#
#  Copyright (C) 2020 Radu Hociung <radu.tests@ohmi.org>
#
#  This program is free software; you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation; either version 2 of the License, or
#  (at your option) any later version.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License along
#  with this program; if not, write to the Free Software Foundation, Inc.,
#  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
#
include $(top_srcdir)/tests/srcpaths.inc
include $(top_srcdir)/tests/integration/rules.inc

P2P_LOG_COMPILER = $(srcdir)/test-it-starts.sh
AM_P2P_LOG_FLAGS = -V "$(PACKAGE_STRING)" -C "--version"

SERVER_LOG_COMPILER = $(srcdir)/test-it-starts.sh
AM_SERVER_LOG_FLAGS = -V "$(PACKAGE_STRING)" -C "--version"

CLIENT_LOG_COMPILER = $(srcdir)/test-it-starts.sh
AM_CLIENT_LOG_FLAGS = -V "$(PACKAGE_STRING)" -C "--version"

TEST_EXTENSIONS += .Tcrypto
TCRYPTO_LOG_COMPILER = $(srcdir)/t_lpback.sh
# AM_SH_LOG_FLAGS = $(crypto_tests)

# Sources common to all releases of the project, and all buildables
# (client/server/p2p/util)
common_sources = \
    ../../../src/openvpn/base64.c           ../../../src/openvpn/base64.h \
    ../../../src/openvpn/buffer.c           ../../../src/openvpn/buffer.h \
    ../../../src/openvpn/crypto.c           ../../../src/openvpn/crypto.h \
    ../../../src/openvpn/error.c            ../../../src/openvpn/error.h \
    ../../../src/openvpn/event.c            ../../../src/openvpn/event.h \
    ../../../src/openvpn/fdmisc.c           ../../../src/openvpn/fdmisc.h \
    ../../../src/openvpn/forward.c          ../../../src/openvpn/forward.h \
                                            ../../../src/openvpn/forward-inline.h \
    ../../../src/openvpn/fragment.c         ../../../src/openvpn/fragment.h \
    ../../../src/openvpn/gremlin.c          ../../../src/openvpn/gremlin.h \
    ../../../src/openvpn/helper.c           ../../../src/openvpn/helper.h \
    ../../../src/openvpn/init.c             ../../../src/openvpn/init.h \
    ../../../src/openvpn/interval.c         ../../../src/openvpn/interval.h \
    ../../../src/openvpn/list.c             ../../../src/openvpn/list.h \
    ../../../src/openvpn/lzo.c              ../../../src/openvpn/lzo.h \
    ../../../src/openvpn/manage.c           ../../../src/openvpn/manage.h \
    ../../../src/openvpn/mbuf.c             ../../../src/openvpn/mbuf.h \
    ../../../src/openvpn/misc.c             ../../../src/openvpn/misc.h \
    ../../../src/openvpn/mroute.c           ../../../src/openvpn/mroute.h \
    ../../../src/openvpn/mss.c              ../../../src/openvpn/mss.h \
    ../../../src/openvpn/mtcp.c             ../../../src/openvpn/mtcp.h \
    ../../../src/openvpn/mtu.c              ../../../src/openvpn/mtu.h \
    ../../../src/openvpn/mudp.c             ../../../src/openvpn/mudp.h \
    ../../../src/openvpn/multi.c            ../../../src/openvpn/multi.h \
    ../../../src/openvpn/ntlm.c             ../../../src/openvpn/ntlm.h \
    ../../../src/openvpn/occ.c              ../../../src/openvpn/occ.h \
                                            ../../../src/openvpn/occ-inline.h \
    ../../../src/openvpn/openvpn.c          ../../../src/openvpn/openvpn.h \
    ../../../src/openvpn/options.c          ../../../src/openvpn/options.h \
    ../../../src/openvpn/otime.c            ../../../src/openvpn/otime.h \
    ../../../src/openvpn/packet_id.c        ../../../src/openvpn/packet_id.h \
    ../../../src/openvpn/perf.c             ../../../src/openvpn/perf.h \
    ../../../src/openvpn/ping.c             ../../../src/openvpn/ping.h \
                                            ../../../src/openvpn/ping-inline.h \
    ../../../src/openvpn/plugin.c           ../../../src/openvpn/plugin.h \
    ../../../src/openvpn/pool.c             ../../../src/openvpn/pool.h \
    ../../../src/openvpn/proto.c            ../../../src/openvpn/proto.h \
    ../../../src/openvpn/proxy.c            ../../../src/openvpn/proxy.h \
    ../../../src/openvpn/push.c             ../../../src/openvpn/push.h \
    ../../../src/openvpn/reliable.c         ../../../src/openvpn/reliable.h \
    ../../../src/openvpn/route.c            ../../../src/openvpn/route.h \
    ../../../src/openvpn/schedule.c         ../../../src/openvpn/schedule.h \
    ../../../src/openvpn/session_id.c       ../../../src/openvpn/session_id.h \
    ../../../src/openvpn/shaper.c           ../../../src/openvpn/shaper.h \
    ../../../src/openvpn/sig.c              ../../../src/openvpn/sig.h \
    ../../../src/openvpn/socket.c           ../../../src/openvpn/socket.h \
    ../../../src/openvpn/socks.c            ../../../src/openvpn/socks.h \
    ../../../src/openvpn/ssl.c              ../../../src/openvpn/ssl.h \
    ../../../src/openvpn/status.c           ../../../src/openvpn/status.h \
    ../../../src/openvpn/tun.c              ../../../src/openvpn/tun.h \
    ../../../src/openvpn/basic.h \
    ../../../src/openvpn/circ_list.h \
    ../../../src/openvpn/common.h \
    ../../../src/openvpn/errlevel.h \
    ../../../src/openvpn/integer.h \
    ../../../src/openvpn/memdbg.h \
    ../../../src/openvpn/openvpn-plugin.h \
    ../../../src/openvpn/syshead.h
    
# If any test is expected to fail (eg, new test, WIP, on TODO list), add it here
# XFAIL_TESTS +=

# TODO: Add @SYSTEMD_LIBS@ test, added @ 027dd7f v2.3.5
# TODO: Add @RESOLVER_LIBS@ test, added @ ae9aff25 2.3.7

# Build options/mutators which I have noticed in config.h, but have not yet
# written a test to exercise. Maybe you can add some. Most such options
# will cause test failures when exercised on their own, without other options
# being enabled, but some fail when specific combinations are enabled.
# Also, not all of these may exist in all releases. I picked them out of the
# 2.3 release, but some may need to be moved further below, under a conditional
# All these options are DISABLED in all current tests, they need to be
# INDIVIDUALLY AND SPECIFICALLY ENABLED in order to test them.
#
# Others are HARDCODED in syshead.h; those have not been included here, since
# they can't be turned off for an off/on test

UNTESTED_mutators_TODO = \
    ENABLE_DEF_AUTH \
    ENABLE_FEATURE_TUN_PERSIST \
    ENABLE_IPROUTE \
    ENABLE_LZO_STUB \
    ENABLE_COMP_STUB \
    ENABLE_MULTIHOME \
    ENABLE_OFB_CFB_MODE \
    ENABLE_PF \
    ENABLE_PKCS11 \
    ENABLE_PORT_SHARE \
    ENABLE_X509ALTUSERNAME \
    ENABLE_STRICT_OPTIONS_CHECK \
    CRYPTO_MDEBUG \
    DEFAULT_PKCS11_MODULE \
    DMALLOC


mutators = $(uNTESTED_mutators_TODO) \
    NDEBUG \
    ENABLE_DEBUG \
    ENABLE_SMALL \
    ENABLE_CLIENT_SERVER \
    ENABLE_CLIENT_ONLY \
    ENABLE_MANAGEMENT \
    ENABLE_HTTP_PROXY \
    ENABLE_FRAGMENT \
    ENABLE_PASSWORD_SAVE \
    ENABLE_SOCKS

# A full complement of features. This is not very useful to answer the 
# does-it-build question because it is equivalent to all #ifdefs being removed
# Builds are more likely to fail when some feature is turned off, but others
# depend on it.
mutate_full =   -DENABLE_FRAGMENT \
                -DENABLE_MANAGEMENT \
                -DENABLE_PASSWORD_SAVE \
                -DENABLE_HTTP_PROXY \
                -DENABLE_SOCKS

mutate_full_CFLAGS =
mutate_full_LIBS   =

# Handle USE_ reorg at 2.3 where mutators were renamed from USE_{LZO,CRYPTO,SSL}
# to ENABLE_{LZO,CRYPTO_SSL}
if !INTEGRATED_openvpn_2_0
# Mutators added after 2.0 but before last 2.1 revision

# In 2.3 at 9b33b5a4b, USE_SSL and USE_CRYPTO were renamed ENABLE_*
mutators +=                 ENABLE_CRYPTO_OPENSSL

# In 2.3 at 74bbc71b7, USE_LZO was renamed to ENABLE_LZO

# TODO: Add test for ENABLE_PUSH_PEER_INFO mutator added at 4f79d3ec (2.1.1 and 2.2)
# Hardcoded in syshead.h
# mutators +=           ENABLE_PUSH_PEER_INFO

base_LDADD         =
if !INTEGRATED_openvpn_2_1
# Mutators added after 2.1 but before last 2.2 revision
if !INTEGRATED_openvpn_2_2
# Mutators added after 2.2 but before last 2.3 revision

# In 2.3 at bdae411, USE_LIBDL was replaced with ENABLE_PLUGIN
mutators +=                 ENABLE_PLUGIN
mutate_ENABLE_PLUGIN =      -DENABLE_PLUGIN -I$(openvpn_includedir)

mutators +=                 ENABLE_LZO \
                            ENABLE_SELINUX \
                            ENABLE_SYSTEMD
mutate_ENABLE_LZO =         -DENABLE_LZO

mutators +=                 ENABLE_CRYPTO

mutate_full        += -DENABLE_SELINUX -DENABLE_SYSTEMD
mutate_full_CFLAGS += @libsystemd_CFLAGS@
mutate_full_LIBS   += @SELINUX_LIBS@ @libsystemd_LIBS@

if !INTEGRATED_openvpn_2_3
# Mutators added after 2.3 but before last 2.4 revision

mutators +=                 ENABLE_LZ4
mutate_ENABLE_LZ4 =         -DENABLE_LZ4 @LZ4_CFLAGS@

mutate_CRYPTO_LIBS_1 =      @OPENSSL_LIBS@

mutate_ENABLE_CRYPTO_1 =    -DENABLE_CRYPTO -DENABLE_CRYPTO_OPENSSL @OPENSSL_CFLAGS@
mutate_ENABLE_CRYPTO_2 =    -DENABLE_CRYPTO -DENABLE_CRYPTO_MBEDTLS @MBEDTLS_CFLAGS@
mutate_CRYPTO_LIBS_2 =      @MBEDTLS_LIBS@

mutate_ENABLE_COMP_STUB =   -DENABLE_COMP_STUB

mutate_full += -DENABLE_LZ4
mutate_full_CFLAGS += @LZ4_CFLAGS@
mutate_full_LIBS += @LZ4_LIBS@

if !INTEGRATED_openvpn_2_4
# Mutators added after 2.4 but before last 2.5 revision

else
# 2.4-only mutators
endif
else
# 2.3-only mutators

mutators +=                 ENABLE_SSL ENABLE_CRYPTO_POLARSSL
mutate_ENABLE_SSL =         -DENABLE_SSL

mutate_SSL_LIBS_1 =         @OPENSSL_SSL_LIBS@
mutate_CRYPTO_LIBS_1 =      @OPENSSL_CRYPTO_LIBS@

mutate_ENABLE_CRYPTO_1 =    -DENABLE_CRYPTO -DENABLE_CRYPTO_OPENSSL @OPENSSL_CRYPTO_CFLAGS@
mutate_ENABLE_CRYPTO_2 =    -DENABLE_CRYPTO -DENABLE_CRYPTO_POLARSSL @POLARSSL_CFLAGS@
mutate_CRYPTO_LIBS_2 =      @POLARSSL_LIBS@
mutate_SSL_LIBS_2 =         @POLARSSL_LIBS@

mutate_ENABLE_COMP_STUB =   -DENABLE_LZO_STUB


endif
else
# 2.2-only mutators
mutators +=                 USE_LIBDL
mutate_ENABLE_PLUGIN =      -DUSE_LIBDL

mutators +=                 USE_LZO
mutate_ENABLE_LZO =         -DUSE_LZO

mutators +=                 USE_CRYPTO USE_SSL
mutate_ENABLE_CRYPTO_1 =    -DUSE_CRYPTO @CRYPTO_CFLAGS@
mutate_ENABLE_SSL =         -DUSE_SSL

mutate_CRYPTO_LIBS_1 =      @CRYPTO_LIBS@
mutate_SSL_LIBS_1 =         @SSL_LIBS@

endif
else
# 2.1-only mutators
mutators +=                 USE_LIBDL
mutate_ENABLE_PLUGIN =      -DUSE_LIBDL

mutators +=                 USE_CRYPTO USE_SSL
mutate_ENABLE_CRYPTO_1 =    -DUSE_CRYPTO @CRYPTO_CFLAGS@
mutate_ENABLE_SSL =         -DUSE_SSL

mutators +=                 USE_LZO
mutate_ENABLE_LZO =         -DUSE_LZO

mutate_CRYPTO_LIBS_1 =      @CRYPTO_LIBS@
mutate_SSL_LIBS_1 =         @SSL_LIBS@

endif
else
# 2.0-only mutators
mutators +=                 USE_LIBDL
mutate_ENABLE_PLUGIN =      -DUSE_LIBDL

mutators +=                 USE_CRYPTO USE_SSL
mutate_ENABLE_CRYPTO_1 =    -DUSE_CRYPTO @CRYPTO_CFLAGS@
mutate_ENABLE_SSL =         -DUSE_SSL

mutators +=                 USE_LZO
mutate_ENABLE_LZO =         -DUSE_LZO

mutate_CRYPTO_LIBS_1 =      @CRYPTO_LIBS@
mutate_SSL_LIBS_1 =         @SSL_LIBS@

endif

if !INTEGRATED_openvpn_2_0
if !INTEGRATED_openvpn_2_1
if !INTEGRATED_openvpn_2_2
if !INTEGRATED_openvpn_2_3
if !INTEGRATED_ovpn_1_0
mutate_ENABLE_PLUGIN += -DPLUGIN_LIBDIR=\"${plugindir}\"
endif
endif
endif
endif
endif

mutate_full        += $(mutate_ENABLE_LZO) $(mutate_ENABLE_PLUGIN)
mutate_full_CFLAGS += @LZO_CFLAGS@
mutate_full_LIBS   += @LZO_LIBS@ @DL_LIBS@

# Sources variations for each version
if !INTEGRATED_openvpn_2_0
# Sources added after 2.0 but before last 2.1 revision
common_sources += \
    $(openvpn_srcdir)/clinat.c              $(openvpn_srcdir)/clinat.h \
    $(openvpn_srcdir)/dhcp.c                $(openvpn_srcdir)/dhcp.h \
    $(openvpn_srcdir)/lladdr.c              $(openvpn_srcdir)/lladdr.h \
    $(openvpn_srcdir)/pf.c                  $(openvpn_srcdir)/pf.h \
    $(openvpn_srcdir)/ps.c                  $(openvpn_srcdir)/ps.h \
    $(openvpn_srcdir)/win32.c               $(openvpn_srcdir)/win32.h

if !INTEGRATED_openvpn_2_1
# Sources added after 2.1 but before last 2.2 revision
common_sources += \
    $(openvpn_srcdir)/httpdigest.c          $(openvpn_srcdir)/httpdigest.h
if !INTEGRATED_openvpn_2_2
# Sources added after 2.2 but before last 2.3 revision
common_sources += \
    $(openvpn_srcdir)/platform.c            $(openvpn_srcdir)/platform.h \
    $(openvpn_srcdir)/console.c             $(openvpn_srcdir)/console.h \
    $(openvpn_srcdir)/crypto_openssl.c      $(openvpn_srcdir)/crypto_openssl.h \
    $(openvpn_srcdir)/crypto_backend.h \
    $(openvpn_srcdir)/mstats.c              $(openvpn_srcdir)/mstats.h \
    $(openvpn_srcdir)/ssl_openssl.c         $(openvpn_srcdir)/ssl_openssl.h \
    $(openvpn_srcdir)/ssl_verify.c          $(openvpn_srcdir)/ssl_verify.h \
    $(openvpn_srcdir)/ssl_verify_openssl.c  $(openvpn_srcdir)/ssl_verify_openssl.h
if UNIT_TESTED_rfc4821
common_sources += \
    $(openvpn_srcdir)/rfc4821.c             $(openvpn_srcdir)/rfc4821.h
endif
if INTEGRATED_ovpn_1_0
# Sources added after 2.2 but before last ovpn/1.0 revision
common_sources += \
    $(openvpn_srcdir)/netlink.c             $(openvpn_srcdir)/netlink.h \
    $(openvpn_srcdir)/balancer.c            $(openvpn_srcdir)/balancer.h
endif
if !INTEGRATED_openvpn_2_3
# Sources added after 2.3 but before last 2.4 revision
common_sources += \
    $(openvpn_srcdir)/argv.c                $(openvpn_srcdir)/arg.h \
    $(openvpn_srcdir)/comp.c                $(openvpn_srcdir)/comp.h \
    $(openvpn_srcdir)/comp-lz4.c            $(openvpn_srcdir)/comp-lz4.h \
    $(openvpn_srcdir)/compstub.c \
    $(openvpn_srcdir)/console_builtin.c \
    $(openvpn_srcdir)/console_systemd.c \
    $(openvpn_srcdir)/crypto_mbedtls.c      $(openvpn_srcdir)/crypto_mbedtls.h \
    $(openvpn_srcdir)/openssl-compat.h \
    $(openvpn_srcdir)/ssl_mbedtls.c         $(openvpn_srcdir)/ssl_mbedtls.h \
    $(openvpn_srcdir)/ssl_verify_mbedtls.c  $(openvpn_srcdir)/ssl_verify_mbedtls.h \
    $(openvpn_srcdir)/tls_crypt.c           $(openvpn_srcdir)/tls_crypt.h
if !INTEGRATED_openvpn_2_4
# Sources added after 2.4 but before last 2.5 revision
if !INTEGRATED_openvpn_2_5
# Sources added after 2.5 but before last 2.6 revision
# Add new versions here
# if !INTEGRATED_openvpn_future_version
# common_source += ...
# else
# endif
else
# 2.5-only sources
endif
else
# 2.4-only sources
endif
else
# 2.3-only sources
common_sources += \
    $(openvpn_srcdir)/ssl_polarssl.c        $(openvpn_srcdir)/ssl_polarssl.h \
    $(openvpn_srcdir)/crypto_polarssl.c     $(openvpn_srcdir)/crypto_polarssl.h \
    $(openvpn_srcdir)/ssl_verify_polarssl.c $(openvpn_srcdir)/ssl_verify_polarssl.h

# note win32_wfp.h was added with 367067f at 2.3.8
common_sources += \
    $(openvpn_srcdir)/win32_wfp.h

endif
else
# 2.2-sources
endif
else
# 2.1-only sources
common_sources += \
    $(openvpn_srcdir)/thread.c              $(openvpn_srcdir)/thread.h
endif
else
# 2.0-only sources
common_sources += \
    $(openvpn_srcdir)/thread.c              $(openvpn_srcdir)/thread.h
base_LDADD         =                        @WIN32_LIBS@
endif


combo_sources =  $(common_sources)
server_sources = $(common_sources)
client_sources = $(common_sources)
util_sources =   $(common_sources)

# Integration tests to be run by developers/maintainers, --enable-unit-tests=all
all_bins =

# FIXME: Fix compile warnings and enable strict integration test w/-Wall -Werror
# Most warnings are caused by #ifdef bugs, ie, dangling, unused code that
# belongs inside an #ifdef but it is outside.
base_CFLAGS        =                        $(TEST_CFLAGS) -Wall
base_CPPFLAGS      =                        -I$(openvpn_srcdir) \
                                            -I$(compat_srcdir)

TESTS = $(client_tests) $(server_tests) $(p2p_tests) $(crypto_tests)
if ENABLE_UNITTESTS_ALL
# TODO: implement crypto mitigations before next release. building with
# --enable-unit-tests=yes will fail until mitigations are implemented.
XFAIL_TESTS += $(crypto_tests)
endif

if ENABLE_UNITTESTS_ALL

crypto_tests = 
server_tests =
client_tests =
p2p_tests =

all_bins += multi.plain
server_tests += server/multi.plain.server
client_tests += client/multi.plain.client
p2p_tests += p2p/multi.plain.p2p
crypto_tests += crypto/multi.plain.Tcrypto

multi_plain_CFLAGS =                        $(base_CFLAGS)
multi_plain_LDADD =                         $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1)
multi_plain_SOURCES =                       $(combo_sources)
multi_plain_CPPFLAGS =                      -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.plugin
server_tests += server/multi.plugin.server

multi_plugin_CFLAGS =                       $(base_CFLAGS)
multi_plugin_LDADD =                        $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            @DL_LIBS@
multi_plugin_SOURCES   =                    $(combo_sources)
multi_plugin_CPPFLAGS  =                    -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.management
server_tests += server/multi.management.server

multi_management_CFLAGS =                   $(base_CFLAGS)
multi_management_LDADD =                    $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1)
multi_management_SOURCES =                  $(combo_sources)
multi_management_CPPFLAGS =                 -DENABLE_CLIENT_SERVER \
                                            -DENABLE_MANAGEMENT \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -I. $(base_CPPFLAGS)

all_bins += multiclient
client_tests += client/multiclient.client
crypto_tests += crypto/multiclient.Tcrypto

multiclient_CFLAGS =                        $(base_CFLAGS)
multiclient_LDADD =                         $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1)
multiclient_SOURCES =                       $(client_sources)
multiclient_CPPFLAGS =                      -DENABLE_CLIENT_SERVER \
                                            -DENABLE_CLIENT_ONLY \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -I. $(base_CPPFLAGS)

all_bins += easy.plain
p2p_tests += p2p/easy.plain.p2p

easy_plain_CFLAGS =                         $(base_CFLAGS)
easy_plain_LDADD =                          $(base_LDADD)
easy_plain_SOURCES =                        $(client_sources)
easy_plain_CPPFLAGS =                       -I. $(base_CPPFLAGS)

all_bins += easy
p2p_tests += p2p/easy.p2p
crypto_tests += crypto/easy.Tcrypto

easy_CFLAGS =                               $(base_CFLAGS)
easy_LDADD =                                $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1)
easy_SOURCES =                              $(client_sources)
easy_CPPFLAGS  =                            $(mutate_ENABLE_CRYPTO_1) \
                                            -I. $(base_CPPFLAGS)

all_bins += easy.plugin
p2p_tests += p2p/easy.plugin.p2p

easy_plugin_CFLAGS =                        $(base_CFLAGS)
easy_plugin_LDADD =                         $(base_LDADD) \
                                            @DL_LIBS@
easy_plugin_SOURCES =                       $(client_sources)
easy_plugin_CPPFLAGS =                      $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

all_bins += easy.management
p2p_tests += p2p/easy.management.p2p

easy_management_CFLAGS =                    $(base_CFLAGS)
easy_management_LDADD =                     $(base_LDADD)
easy_management_SOURCES =                   $(client_sources)
easy_management_CPPFLAGS =                  -DENABLE_MANAGEMENT \
                                            -I. $(base_CPPFLAGS)

all_bins += easy.lzo
p2p_tests += p2p/easy.lzo.p2p
easy_lzo_CFLAGS =                           $(base_CFLAGS)
easy_lzo_LDADD =                            $(base_LDADD) \
                                            @LZO_LIBS@
easy_lzo_SOURCES =                          $(client_sources)
easy_lzo_CPPFLAGS =                         -DENABLE_LZO \
                                            -I. $(base_CPPFLAGS)

if !INTEGRATED_openvpn_2_0
if !INTEGRATED_openvpn_2_1
if !INTEGRATED_openvpn_2_2

all_bins += easy.lzo-compstub
p2p_tests += p2p/easy.lzo-compstub.p2p

easy_lzo_compstub_CFLAGS =                  $(base_CFLAGS)
easy_lzo_compstub_LDADD =                   $(base_LDADD) \
                                            @LZO_LIBS@
easy_lzo_compstub_SOURCES =                 $(client_sources)
easy_lzo_compstub_CPPFLAGS =                -DENABLE_LZO \
                                            $(mutate_ENABLE_COMP_STUB) \
                                            -I. $(base_CPPFLAGS)
endif
endif
endif

all_bins += multi.lzo
server_tests += server/multi.lzo.server

multi_lzo_CFLAGS =                          $(base_CFLAGS)
multi_lzo_LDADD =                           $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            @LZO_LIBS@
multi_lzo_SOURCES =                         $(server_sources)
multi_lzo_CPPFLAGS =                        -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            -I. $(base_CPPFLAGS)

if !INTEGRATED_openvpn_2_0
if !INTEGRATED_openvpn_2_1
if !INTEGRATED_openvpn_2_2
all_bins += multi.lzo-compstub
server_tests += server/multi.lzo-compstub.server

multi_lzo_compstub_CFLAGS =                 $(base_CFLAGS)
multi_lzo_compstub_LDADD =                  $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            @LZO_LIBS@
multi_lzo_compstub_SOURCES =                $(server_sources)
multi_lzo_compstub_CPPFLAGS =               -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_COMP_STUB) \
                                            -I. $(base_CPPFLAGS)
endif
endif
endif

all_bins += multiclient.lzo-plugin
client_tests += client/multiclient.lzo-plugin.client

multiclient_lzo_plugin_CFLAGS =             $(base_CFLAGS)
multiclient_lzo_plugin_LDADD =              $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            @DL_LIBS@ \
                                            @LZO_LIBS@
multiclient_lzo_plugin_SOURCES =            $(server_sources)
multiclient_lzo_plugin_CPPFLAGS =           -DENABLE_CLIENT_SERVER \
                                            -DENABLE_CLIENT_ONLY \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

# Plugins enabled, but not multi. @LD_LIBS@ must not be required to build
all_bins += easy.full.ndebug
p2p_tests += p2p/easy.full.ndebug.p2p

easy_full_ndebug_CFLAGS =                   $(base_CFLAGS) $(mutate_full_CFLAGS)
easy_full_ndebug_LDADD =                    $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            $(mutate_full_LIBS)
easy_full_ndebug_SOURCES =                  $(combo_sources)
easy_full_ndebug_CPPFLAGS =                 -DNDEBUG \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)

# The ndebug build is very similar to the plain build in many versions of the
# project. But there are (or will be) some versions where the ASSERT macro calls
# the standard glibc assert() instead of the openvpn assert_failed() function.
# These versions will be broken if built with -DNDEBUG and where the the
# ASSERT() expression modifies program state. To remove the ndebug test
# in the test branch would leave other source branches vulnerable/blind
# to bugs like ASSERT() that modify state.
# TDLR: Do not remove the _ndebug_ tests.
# Kitchen sink. Everything is enabled. Combo
all_bins += multi.full.ndebug
server_tests += server/multi.full.ndebug.server

multi_full_ndebug_CFLAGS =                  $(base_CFLAGS) $(mutate_full_CFLAGS)
multi_full_ndebug_LDADD =                   $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            $(mutate_full_LIBS)
multi_full_ndebug_SOURCES =                 $(combo_sources)
multi_full_ndebug_CPPFLAGS =                -DNDEBUG \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_CLIENT_SERVER \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)

# Kitchen sink. Everything is enabled. Combo, Small build
# Closest to a swiss army knife, production build (no debug code)
all_bins += multi.full.ndebug.small
server_tests += server/multi.full.ndebug.small.server
crypto_tests += crypto/multi.full.ndebug.small.Tcrypto

multi_full_ndebug_small_CFLAGS =            $(base_CFLAGS) $(mutate_full_CFLAGS)
multi_full_ndebug_small_LDADD =             $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            $(mutate_full_LIBS)
multi_full_ndebug_small_SOURCES =           $(combo_sources)
multi_full_ndebug_small_CPPFLAGS =          -DNDEBUG \
                                            -DENABLE_SMALL \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_CLIENT_SERVER \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)

# Kitchen sink. Everything is enabled. Combo, Debug build
all_bins += multi.full.debug
server_tests += server/multi.full.debug.server

multi_full_debug_CFLAGS =                   $(base_CFLAGS) $(mutate_full_CFLAGS)
multi_full_debug_LDADD =                    $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            $(mutate_full_LIBS)
multi_full_debug_SOURCES =                  $(combo_sources)
multi_full_debug_CPPFLAGS =                 -DENABLE_DEBUG \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_CLIENT_SERVER \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)

# Kitchen sink. Everything is enabled, client only
all_bins += multiclient.full.ndebug
client_tests += client/multiclient.full.ndebug.client

multiclient_full_ndebug_CFLAGS =            $(base_CFLAGS) $(mutate_full_CFLAGS)
multiclient_full_ndebug_LDADD =             $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            $(mutate_full_LIBS)
multiclient_full_ndebug_SOURCES =           $(combo_sources)
multiclient_full_ndebug_CPPFLAGS =          -DNDEBUG \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_CLIENT_SERVER \
                                            -DENABLE_CLIENT_ONLY \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)

if INTEGRATED_openvpn_le_2_3
# Ie, ENABLE_SSL is separate from ENABLE_CRYPTO
all_bins += multi.crypto-nossl
server_tests += server/multi.crypto-nossl.server

multi_crypto_nossl_CFLAGS =                 $(base_CFLAGS)
multi_crypto_nossl_LDADD =                  $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1)
multi_crypto_nossl_SOURCES =                $(server_sources)
multi_crypto_nossl_CPPFLAGS =               -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.crypto-nossl-lzo
server_tests += server/multi.crypto-nossl-lzo.server

multi_crypto_nossl_lzo_CFLAGS =             $(base_CFLAGS)
multi_crypto_nossl_lzo_LDADD =              $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            @LZO_LIBS@
multi_crypto_nossl_lzo_SOURCES =            $(server_sources)
multi_crypto_nossl_lzo_CPPFLAGS =           -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_LZO) \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.crypto-nossl-lzo-plugin
server_tests += server/multi.crypto-nossl-lzo-plugin.server

multi_crypto_nossl_lzo_plugin_CFLAGS =      $(base_CFLAGS)
multi_crypto_nossl_lzo_plugin_LDADD =       $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            @DL_LIBS@ \
                                            @LZO_LIBS@
multi_crypto_nossl_lzo_plugin_SOURCES =     $(server_sources)
multi_crypto_nossl_lzo_plugin_CPPFLAGS =    -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

else

all_bins += multi.crypto2-lzo
server_tests += server/multi.crypto2-lzo.server
crypto_tests += crypto/multi.crypto2-lzo.Tcrypto

multi_crypto2_lzo_CFLAGS =                  $(base_CFLAGS)
multi_crypto2_lzo_LDADD =                   $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            @LZO_LIBS@
multi_crypto2_lzo_SOURCES =                 $(server_sources)
multi_crypto2_lzo_CPPFLAGS =                -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_LZO) \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.crypto2-lz4
server_tests += server/multi.crypto2-lz4.server

multi_crypto2_lz4_CFLAGS =                  $(base_CFLAGS)
multi_crypto2_lz4_LDADD =                   $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            @LZ4_LIBS@
multi_crypto2_lz4_SOURCES =                 $(server_sources)
multi_crypto2_lz4_CPPFLAGS =                -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_2) \
                                            -DENABLE_LZ4 \
                                            -I. $(base_CPPFLAGS)

all_bins += multi.crypto2-lz
server_tests += server/multi.crypto2-lz.server

multi_crypto2_lz_CFLAGS =                   $(base_CFLAGS)
multi_crypto2_lz_LDADD =                    $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            $(mutate_SSL_LIBS_2) \
                                            @LZO_LIBS@ @LZ4_LIBS@
multi_crypto2_lz_SOURCES =                  $(server_sources)
multi_crypto2_lz_CPPFLAGS =                 -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_LZ4 \
                                            $(mutate_ENABLE_LZO) \
                                            -I. $(base_CPPFLAGS)

all_bins += multiclient.crypto2-lzo-plugin
client_tests += client/multiclient.crypto2-lzo-plugin.client
crypto_tests += crypto/multiclient.crypto2-lzo-plugin.Tcrypto

multiclient_crypto2_lzo_plugin_CFLAGS =     $(base_CFLAGS)
multiclient_crypto2_lzo_plugin_LDADD =      $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            $(mutate_SSL_LIBS_2) \
                                            @DL_LIBS@ \
                                            @LZO_LIBS@
multiclient_crypto2_lzo_plugin_SOURCES =    $(server_sources)
multiclient_crypto2_lzo_plugin_CPPFLAGS =   -DENABLE_CLIENT_SERVER \
                                            -DENABLE_CLIENT_ONLY \
                                            $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

endif

if !INTEGRATED_openvpn_2_0
if !INTEGRATED_openvpn_2_1
if !INTEGRATED_openvpn_2_2
# Tests with ssl2
all_bins += easy.ssl2
p2p_tests += p2p/easy.ssl2.p2p
crypto_tests += crypto/easy.ssl2.Tcrypto

easy_ssl2_CFLAGS =                          $(base_CFLAGS)
easy_ssl2_LDADD =                           $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            $(mutate_SSL_LIBS_2)
easy_ssl2_SOURCES =                         $(client_sources)
easy_ssl2_CPPFLAGS =                        $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_SSL) \
                                            -I. $(base_CPPFLAGS)

# Multi combo, only SSL #2 enabled, nothing else
all_bins += multi.ssl2
server_tests += server/multi.ssl2.server
crypto_tests += crypto/multi.ssl2.Tcrypto

multi_ssl2_CFLAGS    =                      $(base_CFLAGS)
multi_ssl2_LDADD     =                      $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            $(mutate_SSL_LIBS_2)
multi_ssl2_SOURCES   =                      $(client_sources)
multi_ssl2_CPPFLAGS  =                      $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_SSL) \
                                            -DENABLE_CLIENT_SERVER \
                                            -I. $(base_CPPFLAGS)

# Kitchen sink. Everything is enabled, client only, with alternate SSL libs #2
all_bins += multiclient.full.ssl2.ndebug
client_tests += client/multiclient.full.ssl2.ndebug.client

multiclient_full_ssl2_ndebug_CFLAGS =       $(base_CFLAGS) $(mutate_full_CFLAGS)
multiclient_full_ssl2_ndebug_LDADD =        $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_2) \
                                            $(mutate_SSL_LIBS_2) \
                                            $(mutate_full_LIBS)
multiclient_full_ssl2_ndebug_SOURCES =      $(combo_sources)
multiclient_full_ssl2_ndebug_CPPFLAGS =     -DNDEBUG \
                                            $(mutate_ENABLE_CRYPTO_2) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -DENABLE_CLIENT_SERVER \
                                            -DENABLE_CLIENT_ONLY \
                                            $(mutate_full) \
                                            -I. $(base_CPPFLAGS)
endif
endif
endif

# Enabled debugging is not supposed to modify behaviour, but sometimes
# active code is forgotten surrounded by #test ENABLE_DEBUG
# this test may help catch those.
all_bins +=  multi.debug
server_tests += server/multi.debug.server
multi_debug_CFLAGS =                        $(base_CFLAGS)
multi_debug_LDADD =                         $(base_LDADD) \
                                            $(mutate_CRYPTO_LIBS_1) \
                                            $(mutate_SSL_LIBS_1) \
                                            @DL_LIBS@ \
                                            @LZO_LIBS@
multi_debug_SOURCES =                       $(server_sources)
multi_debug_CPPFLAGS =                      -DENABLE_DEBUG \
                                            -DENABLE_CLIENT_SERVER \
                                            $(mutate_ENABLE_CRYPTO_1) \
                                            $(mutate_ENABLE_SSL) \
                                            $(mutate_ENABLE_LZO) \
                                            $(mutate_ENABLE_PLUGIN) \
                                            -I. $(base_CPPFLAGS)

check_PROGRAMS = $(all_bins)
endif

# Some of the builds will be checked with t_lpback.sh (--test-crypto)
# t_lpback.log : $(crypto_tests)

# To run multiple tests (LOG_COMPILER's) on the same binary, they must be
# put in different directories, otherwise the output log files would overwrite
# each other

crypto/%.Tcrypto:: %
	$(MKDIR_P) $(dir $@)
	$(LN_S) ../$< $@ || :

server/%.server:: %
	$(MKDIR_P) $(dir $@)
	$(LN_S) ../$< $@ || :

client/%.client:: %
	$(MKDIR_P) $(dir $@)
	$(LN_S) ../$< $@ || :

p2p/%.p2p:: %
	$(MKDIR_P) $(dir $@)
	$(LN_S) ../$< $@ || :
