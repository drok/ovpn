#
#  OpenVPN -- An application to securely tunnel IP networks
#             over a single UDP port, with support for SSL/TLS-based
#             session authentication and key exchange,
#             packet encryption, packet authentication, and
#             packet compression.
#
#  Copyright (C) 2002-2010 OpenVPN Technologies, Inc. <sales@openvpn.net>
#  Copyright (C) 2006-2012 Alon Bar-Lev <alon.barlev@gmail.com>
#

AUTOMAKE_OPTIONS = subdir-objects color-tests parallel-tests nostdinc 1.11

MAINTAINERCLEANFILES = \
	$(srcdir)/Makefile.in

SUBDIRS = openvpnserv plugins

include $(top_srcdir)/build/ltrc.inc

EXTRA_DIST = \
	openvpn/openvpn.vcxproj \
	openvpn/openvpn.vcxproj.filters \
	compat/compat.vcxproj \
	compat/compat.vcxproj.filters

openvpn_openvpn_CPPFLAGS = \
        -I$(top_builddir) \
	-I$(top_srcdir)/include \
	-I$(top_srcdir)/src/compat

openvpn_openvpn_CFLAGS = \
        -fno-strict-aliasing \
	$(TAP_CFLAGS) \
	$(OPTIONAL_CRYPTO_CFLAGS) \
	$(OPTIONAL_LZO_CFLAGS) \
	$(OPTIONAL_PKCS11_HELPER_CFLAGS)
if WIN32
# we want unicode entry point but not the macro
openvpn_openvpn_CFLAGS += -municode -UUNICODE
endif

sbin_PROGRAMS = openvpn/openvpn

openvpn_openvpn_SOURCES = \
	openvpn/base64.c openvpn/base64.h \
	openvpn/balancer.c \
	openvpn/basic.h \
	openvpn/buffer.c openvpn/buffer.h \
	openvpn/circ_list.h \
	openvpn/clinat.c openvpn/clinat.h \
	openvpn/common.h \
	openvpn/crypto.c openvpn/crypto.h openvpn/crypto_backend.h \
	openvpn/crypto_openssl.c openvpn/crypto_openssl.h \
	openvpn/crypto_polarssl.c openvpn/crypto_polarssl.h \
	openvpn/dhcp.c openvpn/dhcp.h \
	openvpn/errlevel.h \
	openvpn/error.c openvpn/error.h \
	openvpn/event.c openvpn/event.h \
	openvpn/fdmisc.c openvpn/fdmisc.h \
	openvpn/forward.c openvpn/forward.h openvpn/forward-inline.h \
	openvpn/fragment.c openvpn/fragment.h \
	openvpn/gremlin.c openvpn/gremlin.h \
	openvpn/helper.c openvpn/helper.h \
	openvpn/httpdigest.c openvpn/httpdigest.h \
	openvpn/lladdr.c openvpn/lladdr.h \
        openvpn/icmp.c \
	openvpn/init.c openvpn/init.h \
	openvpn/integer.h \
	openvpn/interval.c openvpn/interval.h \
	openvpn/list.c openvpn/list.h \
	openvpn/lzo.c openvpn/lzo.h \
	openvpn/manage.c openvpn/manage.h \
	openvpn/mbuf.c openvpn/mbuf.h \
	openvpn/memdbg.h \
	openvpn/misc.c openvpn/misc.h \
	openvpn/platform.c openvpn/platform.h \
	openvpn/console.c openvpn/console.h \
	openvpn/mroute.c openvpn/mroute.h \
	openvpn/mss.c openvpn/mss.h \
	openvpn/mstats.c openvpn/mstats.h \
	openvpn/mtcp.c openvpn/mtcp.h \
	openvpn/mtu.c openvpn/mtu.h \
	openvpn/mudp.c openvpn/mudp.h \
	openvpn/multi.c openvpn/multi.h \
	openvpn/ntlm.c openvpn/ntlm.h \
	openvpn/netlink.c openvpn/netlink.h \
	openvpn/occ.c openvpn/occ.h openvpn/occ-inline.h \
	openvpn/pkcs11.c openvpn/pkcs11.h openvpn/pkcs11_backend.h \
	openvpn/pkcs11_openssl.c \
	openvpn/pkcs11_polarssl.c \
	openvpn/openvpn.c openvpn/openvpn.h \
	openvpn/options.c openvpn/options.h \
	openvpn/otime.c openvpn/otime.h \
	openvpn/packet_id.c openvpn/packet_id.h \
	openvpn/perf.c openvpn/perf.h \
	openvpn/pf.c openvpn/pf.h openvpn/pf-inline.h \
	openvpn/ping.c openvpn/ping.h openvpn/ping-inline.h \
	openvpn/plugin.c openvpn/plugin.h \
	openvpn/pool.c openvpn/pool.h \
	openvpn/proto.c openvpn/proto.h \
	openvpn/proxy.c openvpn/proxy.h \
	openvpn/ps.c openvpn/ps.h \
	openvpn/push.c openvpn/push.h \
	openvpn/pushlist.h \
	openvpn/reliable.c openvpn/reliable.h \
	openvpn/route.c openvpn/route.h \
	openvpn/rfc4821.c openvpn/rfc4821.h \
	openvpn/schedule.c openvpn/schedule.h \
	openvpn/session_id.c openvpn/session_id.h \
	openvpn/shaper.c openvpn/shaper.h \
	openvpn/sig.c openvpn/sig.h \
	openvpn/socket.c openvpn/socket.h \
	openvpn/socks.c openvpn/socks.h \
	openvpn/ssl.c openvpn/ssl.h  openvpn/ssl_backend.h \
	openvpn/ssl_openssl.c openvpn/ssl_openssl.h \
	openvpn/ssl_polarssl.c openvpn/ssl_polarssl.h \
	openvpn/ssl_common.h \
	openvpn/ssl_verify.c openvpn/ssl_verify.h openvpn/ssl_verify_backend.h \
	openvpn/ssl_verify_openssl.c openvpn/ssl_verify_openssl.h \
	openvpn/ssl_verify_polarssl.c openvpn/ssl_verify_polarssl.h \
	openvpn/status.c openvpn/status.h \
	openvpn/syshead.h \
	openvpn/tun.c openvpn/tun.h \
	openvpn/win32.h openvpn/win32.c \
	openvpn/cryptoapi.h openvpn/cryptoapi.c

noinst_HEADERS = \
        openvpn/balancer.h \
        openvpn/icmp.h \
        openvpn/quirks.h

if GIT_CHECKOUT
openvpn_openvpn_SOURCES += \
	../config-version.h
endif

openvpn_openvpn_LDADD = \
	compat/libcompat.la \
	$(SOCKETS_LIBS) \
	$(OPTIONAL_LZO_LIBS) \
	$(OPTIONAL_PKCS11_HELPER_LIBS) \
	$(OPTIONAL_CRYPTO_LIBS) \
	$(OPTIONAL_SELINUX_LIBS) \
	$(OPTIONAL_DL_LIBS)
if WIN32
openvpn_openvpn_SOURCES += openvpn/openvpn_win32_resources.rc
openvpn_openvpn_LDADD += -lgdi32 -lws2_32 -lwininet -lcrypt32 -liphlpapi -lwinmm
endif

EXTRA_LTLIBRARIES = compat/libcompat.la

compat_libcompat_la_SOURCES = \
	compat/compat.h \
	compat/compat-stdbool.h \
	compat/compat-dirname.c \
	compat/compat-basename.c \
	compat/compat-daemon.c \
	compat/compat-inet_ntop.c \
	compat/compat-inet_pton.c

compat_libcompat_la_CPPFLAGS = \
        -I$(top_builddir)