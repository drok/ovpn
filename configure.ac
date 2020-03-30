dnl  OpenVPN -- An application to securely tunnel IP networks
dnl             over a single UDP port, with support for SSL/TLS-based
dnl             session authentication and key exchange,
dnl             packet encryption, packet authentication, and
dnl             packet compression.
dnl
dnl  Copyright (C) 2002-2017 OpenVPN Technologies, Inc. <sales@openvpn.net>
dnl  Copyright (C) 2006-2012 Alon Bar-Lev <alon.barlev@gmail.com>
dnl
dnl  This program is free software; you can redistribute it and/or modify
dnl  it under the terms of the GNU General Public License as published by
dnl  the Free Software Foundation; either version 2 of the License, or
dnl  (at your option) any later version.
dnl
dnl  This program is distributed in the hope that it will be useful,
dnl  but WITHOUT ANY WARRANTY; without even the implied warranty of
dnl  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
dnl  GNU General Public License for more details.
dnl
dnl  You should have received a copy of the GNU General Public License along
dnl  with this program; if not, write to the Free Software Foundation, Inc.,
dnl  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

dnl Process this file with autoconf to produce a configure script.

AC_PREREQ(2.50)

AC_INIT([OpenVPN], [2.0.3_rc1], [openvpn-users@lists.sourceforge.net], [openvpn])
AM_CONFIG_HEADER(config.h)
AC_CONFIG_SRCDIR(syshead.h)
AC_CONFIG_MACRO_DIR([m4])

AC_ARG_ENABLE(lzo,
   [  --disable-lzo           Disable LZO compression support],
   [LZO="$enableval"],
   [LZO="yes"]
)

AC_ARG_ENABLE(crypto,
   [  --disable-crypto        Disable OpenSSL crypto support],
   [CRYPTO="$enableval"],
   [CRYPTO="yes"]
)

AC_ARG_ENABLE(ssl,
   [  --disable-ssl           Disable OpenSSL SSL support for TLS-based key exchange],
   [SSL="$enableval"],
   [SSL="yes"]
)

AC_ARG_ENABLE(multi,
   [  --disable-multi         Disable client/server support (--mode server + client mode)],
   [MULTI="$enableval"],
   [MULTI="yes"]
)

AC_ARG_ENABLE(server,
   [  --disable-server        Disable server support only (but retain client support)],
   [MULTI_SERVER="$enableval"],
   [MULTI_SERVER="yes"]
)

AC_ARG_ENABLE(plugins,
   [  --disable-plugins       Disable plug-in support],
   [PLUGINS="$enableval"],
   [PLUGINS="yes"]
)

AC_ARG_ENABLE(management,
   [  --disable-management    Disable management server support],
   [MANAGEMENT="$enableval"],
   [MANAGEMENT="yes"]
)

AC_ARG_ENABLE(socks,
   [  --disable-socks         Disable Socks support],
   [SOCKS="$enableval"],
   [SOCKS="yes"]
)

AC_ARG_ENABLE(http,
   [  --disable-http          Disable HTTP proxy support],
   [HTTP_PROXY="$enableval"],
   [HTTP_PROXY="yes"]
)

AC_ARG_ENABLE(fragment,
   [  --disable-fragment      Disable internal fragmentation support (--fragment)],
   [FRAGMENT="$enableval"],
   [FRAGMENT="yes"]
)

AC_ARG_ENABLE(debug,
   [  --disable-debug         Disable debugging support (disable gremlin and verb 7+ messages)],
   [DEBUG="$enableval"],
   [DEBUG="yes"]
)

AC_ARG_ENABLE(small,
   [  --enable-small          Enable smaller executable size (disable OCC, usage message, and verb 4 parm list)],
   [SMALL="$enableval"],
   [SMALL="no"]
)

AC_ARG_ENABLE(pthread,
   [  --enable-pthread        Enable pthread support (Experimental for OpenVPN 2.0)],
   [PTHREAD="$enableval"],
   [PTHREAD="no"]
)

AC_ARG_ENABLE(password-save,
   [  --enable-password-save  Allow --askpass and --auth-user-pass passwords to be read from a file],
   [PASSWORD_SAVE="$enableval"],
   [PASSWORD_SAVE="no"]
)

AC_ARG_ENABLE(iproute2,
   [  --enable-iproute2       Enable support for iproute2],
   AC_DEFINE(CONFIG_FEATURE_IPROUTE, 1, [enable iproute2 support])
)

AC_ARG_ENABLE(strict,
   [  --enable-strict         Enable strict compiler warnings (debugging option)],
   [STRICT="$enableval"],
   [STRICT="no"]
)

AC_ARG_ENABLE(pedantic,
   [  --enable-pedantic       Enable pedantic compiler warnings, will not generate a working executable (debugging option)],
   [PEDANTIC="$enableval"],
   [PEDANTIC="no"]
)

AC_ARG_ENABLE(profiling,
   [  --enable-profiling      Enable profiling (debugging option)],
   [PROFILE="$enableval"],
   [PROFILE="no"]
)

AC_ARG_ENABLE(strict-options,
   [  --enable-strict-options Enable strict options check between peers (debugging option)],
   [STRICT_OPTIONS="$enableval"],
   [STRICT_OPTIONS="no"]
)

AC_ARG_WITH(ssl-headers,
   [  --with-ssl-headers=DIR  Crypto/SSL Include files location],
   [CS_HDR_DIR="$withval"]
   [CPPFLAGS="$CPPFLAGS -I$withval"]
)

AC_ARG_WITH(ssl-lib,
   [  --with-ssl-lib=DIR      Crypto/SSL Library location],
   [LDFLAGS="$LDFLAGS -L$withval"]
)

AC_ARG_WITH(lzo-headers,
   [  --with-lzo-headers=DIR  LZO Include files location],
   [LZO_HDR_DIR="$withval"]
   [CPPFLAGS="$CPPFLAGS -I$withval"]
)

AC_ARG_WITH(lzo-lib,
   [  --with-lzo-lib=DIR      LZO Library location],
   [LDFLAGS="$LDFLAGS -L$withval"]
)

AC_ARG_WITH(ifconfig-path,
   [  --with-ifconfig-path=PATH   Path to ifconfig tool],
   [IFCONFIG="$withval"],
   [AC_PATH_PROG([IFCONFIG], [ifconfig], [ifconfig], [$PATH:/usr/local/sbin:/usr/sbin:/sbin])]
)
AC_DEFINE_UNQUOTED(IFCONFIG_PATH, "$IFCONFIG", [Path to ifconfig tool])

AC_ARG_WITH(iproute-path,
   [  --with-iproute-path=PATH    Path to iproute tool],
   [IPROUTE="$withval"],
   [AC_PATH_PROG([IPROUTE], [ip], [ip], [$PATH:/usr/local/sbin:/usr/sbin:/sbin])]
)
AC_DEFINE_UNQUOTED(IPROUTE_PATH, "$IPROUTE", [Path to iproute tool])


AC_ARG_WITH(route-path,
   [  --with-route-path=PATH  Path to route tool],
   [ROUTE="$withval"],
   [AC_PATH_PROG([ROUTE], [route], [route], [$PATH:/usr/local/sbin:/usr/sbin:/sbin])]
)
AC_DEFINE_UNQUOTED(ROUTE_PATH, "$ROUTE", [Path to route tool])

AC_ARG_WITH(mem-check,
   [  --with-mem-check=TYPE  Build with debug memory checking, TYPE = dmalloc or valgrind],
   [MEMCHECK="$withval"]
)

dnl Guess host type.
AC_CANONICAL_HOST
AC_CANONICAL_SYSTEM
AM_INIT_AUTOMAKE(openvpn, [$PACKAGE_VERSION])

dnl fix search path, to allow compilers to find syshead.h
CPPFLAGS="$CPPFLAGS -I${srcdir}"

dnl check target OS
openvpn_target=$target
if test $target_alias; then
  openvpn_target=$target_alias
fi
AC_DEFINE_UNQUOTED(TARGET_ALIAS, "$openvpn_target", [A string representing our target])
case "$target" in
*linux*)
	AC_DEFINE(TARGET_LINUX, 1, [Are we running on Linux?])
	dnl RH9 SSL headers workaround
        if test -z $CS_HDR_DIR && test "$CRYPTO" = "yes"; then
           CPPFLAGS="$CPPFLAGS $(pkg-config --cflags openssl 2>/dev/null)"
        fi
	;;
*solaris*)
	AC_DEFINE(TARGET_SOLARIS, 1, [Are we running on Solaris?])
	;;
*openbsd*)
	AC_DEFINE(TARGET_OPENBSD, 1, [Are we running on OpenBSD?])
	;;
*freebsd*)
	AC_DEFINE(TARGET_FREEBSD, 1, [Are we running on FreeBSD?])
	;;
*netbsd*)
	AC_DEFINE(TARGET_NETBSD, 1, [Are we running NetBSD?])
	;;
*darwin*)
	dnl some Mac OS X tendering (we use vararg macros...)
	AC_DEFINE(TARGET_DARWIN, 1, [Are we running on Mac OS X?])
	CPPFLAGS="$CPPFLAGS -no-cpp-precomp"
	;;
*mingw*)
	AC_MSG_RESULT([WARNING: configure support for mingw is incomplete])
	AC_MSG_RESULT([WARNING: use makefile.w32 instead])
	WIN32_LIBS="-lgdi32 -lwsock32"
	OPENVPN_ADD_LIBS(-lgdi32)
	OPENVPN_ADD_LIBS(-lwsock32)
	;;

esac
AC_SUBST(WIN32_LIBS)

dnl Checks for programs.
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_GCC_TRADITIONAL
AC_PROG_GREP
AM_PROG_CC_C_O
AC_PATH_PROG([VALGRIND], [valgrind], [echo Failing test because Valgrind is not installed && false])
AC_PROG_SED

dnl Checks for header files.
AC_HEADER_STDC

dnl Checks for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_C_INLINE
AC_C_VOLATILE
AC_TYPE_OFF_T
AC_TYPE_PID_T
AC_TYPE_SIZE_T
AC_TYPE_UID_T
AC_HEADER_TIME
AX_CPP_VARARG_MACRO_ISO
AX_CPP_VARARG_MACRO_GCC
AX_EMPTY_ARRAY

dnl Check for more header files.
AC_HEADER_SYS_WAIT
AC_CHECK_HEADERS(sys/time.h sys/socket.h sys/ioctl.h sys/stat.h dnl
		 sys/mman.h fcntl.h sys/file.h stdlib.h stdint.h dnl
		 stdarg.h unistd.h signal.h stdio.h string.h dnl
		 strings.h ctype.h errno.h syslog.h pwd.h grp.h dnl
		 net/if_tun.h net/if.h stropts.h sys/sockio.h dnl
		 netinet/in.h netinet/in_systm.h netinet/ip.h dnl
		 netinet/if_ether.h netinet/tcp.h resolv.h arpa/inet.h dnl
		 netdb.h sys/uio.h linux/if_tun.h linux/sockios.h dnl
		 linux/types.h sys/poll.h sys/epoll.h dnl
)
AC_CHECK_HEADERS(linux/errqueue.h,,,
	[#ifdef HAVE_LINUX_TYPES_H
	 # include <linux/types.h>
	 #endif
	])
AC_CACHE_SAVE

dnl check that in_addr_t is defined
AC_CHECK_TYPE(
	[in_addr_t],
	[],
	[AC_DEFINE(in_addr_t, uint32_t, [Some systems don't define in_addr_t])],
	[#include "syshead.h"])

dnl check for basic types
AC_CHECK_TYPE(
	[uint8_t],
	[],
	[AC_DEFINE(uint8_t, unsigned char, [8-bit unsigned type])],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[uint16_t],
	[],
	[AC_DEFINE(uint16_t, unsigned char, [16-bit unsigned type])],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[uint32_t],
	[],
	[AC_DEFINE(uint32_t, unsigned long, [32-bit unsigned type])],
	[#include "syshead.h"])

dnl check for IPv6 types
AC_CHECK_TYPE(
	[struct tun_pi],
	[AC_DEFINE(HAVE_TUN_PI, 1, [struct tun_pi needed for IPv6 support])],
	[],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[struct iphdr],
	[AC_DEFINE(HAVE_IPHDR, 1, [struct iphdr needed for IPv6 support])],
	[],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[struct iovec],
	[AC_DEFINE(HAVE_IOVEC, 1, [struct iovec needed for IPv6 support])],
	[],
	[#include "syshead.h"])

dnl check for extended socket error types
AC_CHECK_TYPE(
	[struct sock_extended_err],
	[AC_DEFINE(HAVE_SOCK_EXTENDED_ERR, 1, [struct sock_extended_err needed for extended socket error support])],
	[],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[struct msghdr],
	[AC_DEFINE(HAVE_MSGHDR, 1, [struct msghdr needed for extended socket error support])],
	[],
	[#include "syshead.h"])
AC_CHECK_TYPE(
	[struct cmsghdr],
	[AC_DEFINE(HAVE_CMSGHDR, 1, [struct cmsghdr needed for extended socket error support])],
	[],
	[#include "syshead.h"])

AC_CHECK_SIZEOF(unsigned int)
AC_CHECK_SIZEOF(unsigned long)

AC_CACHE_SAVE

dnl check for other types
TYPE_SOCKLEN_T
AC_TYPE_SIGNAL

dnl Check for libsocket
AX_SEARCH_LIBS(SOCKET, socket, socket)

dnl Check for libnsl
AX_SEARCH_LIBS(SOCKET, inet_ntoa, nsl)

dnl Check for libresolv
AX_SEARCH_LIBS(SOCKET, gethostbyname, resolv nsl)

dnl optional library functions
AC_FUNC_FORK
AC_CHECK_FUNCS(daemon chroot getpwnam setuid nice system getpid dup dup2 dnl
	       getpass strerror syslog openlog mlockall getgrnam setgid dnl
	       setgroups stat flock readv writev setsockopt getsockopt dnl
	       setsid chdir gettimeofday putenv getpeername unlink dnl
               poll chsize ftruncate)
AC_CACHE_SAVE

dnl Required library functions
AC_FUNC_MEMCMP

AC_CHECK_FUNCS(socket recv recvfrom send sendto listen dnl
	       accept connect bind select gethostbyname dnl
               inet_ntoa time ctime memset vsnprintf, [],
	       [AC_MSG_ERROR([Required library function not found])])

# Memory debug with openssl Detection ------------------------------------------
AX_SEARCH_LIBS(OPENSSL_MEMDEBUG, CRYPTO_mem_ctrl, ssl)

# Memory debug with valgrind Detection -----------------------------------------
AC_CHECK_HEADER([valgrind/memcheck.h])

dnl
dnl check libraries
dnl

dnl Checking for a working epoll
AC_CHECKING([for working epoll implementation])
OLDLDFLAGS="$LDFLAGS"
LDFLAGS="$LDFLAGS -Wl,--fatal-warnings"
AC_CHECK_FUNCS(epoll_create, AC_DEFINE([HAVE_EPOLL_CREATE], 1, []))
LDFLAGS="$OLDLDFLAGS"

dnl
dnl check for valgrind tool
dnl

if test "$MEMCHECK" = "valgrind"; then
   AS_IF([test "$ac_cv_header_valgrind_memcheck_h" = ""],
        [AC_MSG_ERROR([valgrind headers not found.])])
   AC_DEFINE(USE_VALGRIND, 1, [Use valgrind memory debugging library])
   CFLAGS="-g -fno-inline"
fi

dnl
dnl check for pthread library
dnl

if test "$PTHREAD" = "yes"; then
  AC_CHECKING([for pthread support])
  AC_MSG_RESULT([********* WARNING: pthread support is experimental for OpenVPN 2.0])
  ACX_PTHREAD(
        [
	    case "$target" in
	    *openbsd*)
		AC_MSG_RESULT([WARNING: pthread support on OpenBSD is unstable!])
		CFLAGS="$CFLAGS -pthread"
		;;
	    esac
	    LIBS="$PTHREAD_LIBS $LIBS"
	    CFLAGS="$CFLAGS $PTHREAD_CFLAGS"
	    CC="$PTHREAD_CC"
	    AC_DEFINE(USE_PTHREAD, 1, [Use pthread-based multithreading])
	],
	[
	    AC_MSG_RESULT([I don't know how to build with pthread support on this platform.])
	    AC_MSG_ERROR([try ./configure --disable-pthread])
	])
fi

dnl
dnl check for dmalloc library
dnl
AC_CHECKING([for dmalloc Library and Header files])

# get around bug in dmalloc.h which is unaware that strdup is defined as a macro
# Fixes configure issue "WARNING: dmalloc.h: present but cannot be compiled"
AX_SEARCH_LIBS(DMALLOC, [dmalloc_malloc], [dmalloc])
AC_SUBST(DMALLOC_LIBS)

DMALLOC_CFLAGS="-D_HAVE_STRING_ARCH_strndup"
saved_CFLAGS="${CFLAGS}"
CFLAGS="$DMALLOC_CFLAGS" 
AC_CHECK_HEADER([dmalloc.h])
CFLAGS="${saved_CFLAGS}"
AC_SUBST(DMALLOC_CFLAGS)

dnl
dnl Check for dlopen -- first try libc then libdl.
dnl
AC_CHECKING([for libdl Library and Header files])
AX_SEARCH_LIBS(DL, [dlopen], [dl])
AC_CHECK_HEADER([dlfcn.h])
AC_SUBST(DL_LIBS)

dnl
dnl check for LZO library
dnl

AC_CHECKING([for LZO Library and Header files])
AX_SEARCH_LIBS(LZO, lzo1x_1_15_compress, [lzo2 lzo])
AC_CHECK_HEADERS([lzo/lzo1x.h lzo1x.h])
AC_SUBST(LZO_LIBS)

dnl
dnl check for OpenSSL-crypto library
dnl

AC_CHECKING([for OpenSSL Crypto Library and Header files])
AX_SEARCH_LIBS(CRYPTO, EVP_CIPHER_CTX_init, [crypto])
AC_CHECK_HEADERS(openssl/evp.h)
AC_SUBST(CRYPTO_LIBS)

dnl
dnl check for OpenSSL-SSL library
dnl

AC_CHECKING([for OpenSSL SSL Library and Header files])
AX_SEARCH_LIBS(SSL, SSL_CTX_new, [ssl])
AC_CHECK_HEADERS(openssl/ssl.h)
AC_SUBST(SSL_LIBS)

dnl
dnl check for Memory debugging capabilities of OpenSSL-SSL library
dnl

AC_CHECKING([for Memory Debugging Capabilities in OpenSSL Library])
AX_SEARCH_LIBS(SSL, CRYPTO_mem_ctrl, ssl)

dnl
dnl Enable optional build flavours using available libraries
dnl

if test "$LZO" = "yes"; then
    AS_IF([test "$ac_cv_search_lzo1x_1_15_compress" = "no"],
	    [AC_MSG_ERROR([LZO library was not found])]
    )
    AS_IF([test "$ac_cv_header_lzo_lzo1x_h" = "" -a "$ac_cv_header_lzo1x_h" = ""],
	    [AC_MSG_ERROR([LZO headers were not found])]
    )
    AS_IF([test "$ac_cv_header_lzo_lzo1x_h" != ""],
	AC_DEFINE(LZO_HEADER_DIR, 1, [Use lzo/ directory prefix for LZO header files (for LZO 2.0)])
    )
    OPENVPN_ADD_LIBS($ac_cv_search_lzo1x_1_15_compress)
    AC_DEFINE(USE_LZO, 1, [Use LZO compression library])
fi

if test "$CRYPTO" = "yes"; then
    AS_IF([test "$ac_cv_search_EVP_CIPHER_CTX_init" = "no"],
	    [AC_MSG_ERROR([OpenSSL Crypto library not found.])]
    )
    AS_IF([test "$ac_cv_header_openssl_evp_h" = ""],
	    [AC_MSG_ERROR([OpenSSL Crypto headers not found.])],[
	    AC_CHECKING([that OpenSSL Library is at least version 0.9.6])
	    AC_EGREP_CPP(yes,
	      [
		#include "openssl/evp.h"
		#if SSLEAY_VERSION_NUMBER >= 0x00906000L
		  yes
		#endif
	      ],
	      [
		AC_CHECK_FUNCS(EVP_CIPHER_CTX_set_key_length)

		dnl check for OpenSSL crypto acceleration capability
		AC_CHECK_HEADERS(openssl/engine.h)
		AC_CHECK_FUNCS(ENGINE_load_builtin_engines)
		AC_CHECK_FUNCS(ENGINE_register_all_complete)
		AC_CHECK_FUNCS(ENGINE_cleanup)
	      ],
	      [AC_MSG_ERROR([OpenSSL crypto Library is too old.])]
	    )]
    )
    AC_DEFINE(USE_CRYPTO, 1, [Use OpenSSL crypto library])
    OPENVPN_ADD_LIBS($ac_cv_search_EVP_CIPHER_CTX_init)
    AS_IF([test "$SSL" = "yes"],[
	AS_IF([test "$ac_cv_search_SSL_CTX_new" = "no"],
		[AC_MSG_ERROR([OpenSSL SSL library not found.])]
	)
	AS_IF([test "$ac_cv_header_openssl_ssl_h" = ""],
		[AC_MSG_ERROR([OpenSSL SSL headers not found.])]
	)
	OPENVPN_ADD_LIBS($ac_cv_search_SSL_CTX_new)
	AC_DEFINE(USE_SSL, 1, [Use OpenSSL SSL library])
	]
    )
fi

if test "$MEMCHECK" = "ssl"; then
    AS_IF([test "$ac_cv_search_ssl_CRYPTO_mem_ctrl" = "no"],
        [AC_MSG_ERROR([Memory Debugging function in OpenSSL library not found.])]
    )
    AC_DEFINE(CRYPTO_MDEBUG, 1, [Use memory debugging function in OpenSSL])
    AC_MSG_RESULT([NOTE: OpenSSL library must be compiled with CRYPTO_MDEBUG])

elif test "$MEMCHECK" = "dmalloc"; then
    AS_IF([test "$ac_cv_search_dmalloc_malloc" != ""],
	    [OPENVPN_ADD_LIBS($ac_cv_search_dmalloc_malloc)],
	    [AC_MSG_ERROR([dmalloc library not found.])]
    )
    AS_IF([test "$ac_cv_header_dmalloc_h" != ""],,
	[AC_MSG_ERROR([dmalloc headers not found.])]
    )
    AC_DEFINE(DMALLOC, 1, [Use dmalloc memory debugging library])
    ]
fi

if test "$PLUGINS" = "yes"; then
    AS_IF([test "$ac_cv_search_dlopen" = "no"],
	    [AC_MSG_RESULT([libdl library not found.])]
    )
    AS_IF([test "$ac_cv_header_dlfcn_h" = ""],
	    [AC_MSG_RESULT([libdl headers not found.])]
    )
    OPENVPN_ADD_LIBS($ac_cv_search_dlopen)
    AC_DEFINE(USE_LIBDL, 1, [Use libdl for dynamic library loading])
fi



dnl enable multi-client mode
if test "$MULTI" = "yes"; then
   AC_DEFINE(ENABLE_CLIENT_SERVER, 1, [Enable client/server capability])
fi

dnl enable client mode only, not server
if test "$MULTI_SERVER" = "no"; then
   AC_DEFINE(ENABLE_CLIENT_ONLY, 1, [Enable client capability only])
fi

dnl enable management server capability
if test "$MANAGEMENT" = "yes"; then
   AC_DEFINE(ENABLE_MANAGEMENT, 1, [Enable management server capability])
fi

dnl enable socks
if test "$SOCKS" = "yes"; then
   AC_DEFINE(ENABLE_SOCKS, 1, [Enable Socks proxy support])
fi

dnl enable HTTP proxy
if test "$HTTP_PROXY" = "yes"; then
   AC_DEFINE(ENABLE_HTTP_PROXY, 1, [Enable HTTP proxy support])
fi

dnl enable debugging
if test "$DEBUG" = "yes"; then
   AC_DEFINE(ENABLE_DEBUG, 1, [Enable debugging support])
fi

dnl enable small size optimizations
if test "$SMALL" = "yes"; then
   AC_DEFINE(ENABLE_SMALL, 1, [Enable smaller executable size])
fi

dnl enable --fragment
if test "$FRAGMENT" = "yes"; then
   AC_DEFINE(ENABLE_FRAGMENT, 1, [Enable internal fragmentation support])
fi

dnl enable strict compiler warnings
if test "$STRICT" = "yes"; then
   CFLAGS="$CFLAGS -Wall -Wpointer-arith -Wsign-compare -Wno-unused-parameter -Wno-unused-function"
fi

dnl enable pedantic compiler warnings
if test "$PEDANTIC" = "yes"; then
   CFLAGS="$CFLAGS -ansi -pedantic"
fi

dnl enable profiling
if test "$PROFILE" = "yes"; then
   CFLAGS="$CFLAGS -pg -DENABLE_PROFILING"
fi

dnl enable strict options check between peers
if test "$STRICT_OPTIONS" = "yes"; then
   AC_DEFINE(STRICT_OPTIONS_CHECK, 1, [Enable strict options check between peers])
fi

dnl enable password save
if test "$PASSWORD_SAVE" = "yes"; then
   AC_DEFINE(ENABLE_PASSWORD_SAVE, 1, [Allow --askpass and --auth-user-pass passwords to be read from a file])
fi

AM_CONDITIONAL([GIT_CHECKOUT], [test "${GIT_CHECKOUT}" = "yes"])

AC_CONFIG_FILES([Makefile openvpn.spec config-win32.h install-win32/openvpn.nsi])

# ######################## Tree-Structure Versioning ###########################
dnl # As the project evolves, the source may be reorganized repeatedly, with files
dnl # moved or renamed, directories created or removed, etc.
dnl # In order to inform the test suite (which must work on any source structure),
dnl # a $tree_structure_version variable is tracked. Based on this variable,
dnl # the testsuite defines the source paths appropriately.
dnl # When the source is reorganized next, this variable should be explicitly set,
dnl # in and tests/srcpaths.inc file in the tests repo should be updated appropriately.
dnl # Adding new components (eg. src/plugins), without moving existing sources, is
dnl # not reorganizing, so a new TREE_VERSION conditional is not needed. In this case,
dnl # simply add "plugins_srcdir=..." to tests/srcpaths.inc under the current
dnl # TREE_VERSION conditional.
# The early versions of the project did not have this infrastructure, so a
# $tree_structure_version is detected.

# Legacy trees have to be detected.
if test "$ac_unique_file" = "syshead.h" ; then
 tree_structure_version="2.0"
elif test "$ac_unique_file" = "src/openvpn/syshead.h" ; then
 tree_structure_version="2.3"
fi
# Do not add more. New trees set the tree_structure_version directly, below.

# tree_structure_version="5.7"
AM_CONDITIONAL([TREE_VERSION_2_0], [test "$tree_structure_version" = "2.0"])
AM_CONDITIONAL([TREE_VERSION_2_3], [test "$tree_structure_version" = "2.3"])
AM_CONDITIONAL([TREE_VERSION_FUTURE_EXAMPLE], [test "$tree_structure_version" = "5.7"])
# #################### END Tree-Structure Versioning ###########################

# ######################## Feature Implementations ############################
# 1. When work a new feature starts, add both an IMPLEMENTED_{FEATURE}
#    conditional here, and a UNIT_TESTED_{FEATURE} further below, both set to
#    [false].
# 2. Commit the two conditionals to both the source repo and the test repo.
# 3. Implement the unit test. Toggle UNIT_TESTED_{FEATURE} to [true]
# 4. Commit the unit test and the UNIT_TESTED_{FEATURE} conditional to the
#    test repo.
# 5. Implement the feature. Toggle IMPLEMENTED_{FEATURE} to [true]
# 6. Commit the implementation and the IMPLEMENTED_{FEATURE} conditional *ONLY*
#    to the source repo.
# 7. Test, debug, improve the unit test until coverage is good enough.
# 8. Commit implementation fixes to the source tree.
# 9. Commit unit test fixes to the test tree.
# 10. Merge unit tree into implementation tree.
# 11. When features are obsolete/removed, toggle only IMPLEMENTED_{FEATURE} to
#     false, remove the integration, and commit. Do not remove the unit test,
#     it is still useful to test and maintain the obsolete feature in old
#     releases. The test will no longer run on new releases, where the FEATURE
#     is no longer IMPLEMENTED_{}.
#
# Adding tests for pre-existing features. The implementations must be detected,
# cannot be assumed either false nor true. Then, the unit-test will be
# automatically disabled when merged into source trees pre-dating the feature's
# introduction.
# eg, check that the implementation source file exists in the same directory as
# the AC_CONFIG_SRCDIR() item above:
# AM_CONDITIONAL([IMPLEMENTED_base64], [test -f $(dirname "$srcdir/$ac_unique_file")/base64.c])
#
# IMPORTANT: If you are changing an older branch, such that the "grep-ed"
# match signature will no longer match, do not update the signature.
# Instead, replace it with "AM_CONDITIONAL([IMPLEMENTED_xxx_Y_Z], [true])",
# and commit it to the source tree, in the same commit as your source changes,
# but *not* the tests repo.
# This way, if your bug fix gets merged into another branch, the detection
# will be updated as well, and the test suite will continue working in that
# destination branch.
#
# At the end of this process, the source repo/branch (eg, "master") will contain
# a tested implementation and the unit tests, and the test repo ("tests") will
# contain only the unit tests, in a form that can be merged to any branch of the
# source tree, including old releases, to backtest old code with the newest
# tests.
# In the unit test tree, add the following to test a feature in a backwards
# compatible way (ie, skipping test where the feature is not implemented);
# in tests/Makefile.am:
#
# if UNIT_TESTED_feature
# SUBDIRS += unit/feature
# endif

AM_CONDITIONAL([IMPLEMENTED_base64_2_0],
    [test -f $(dirname "$srcdir/$ac_unique_file")/base64.c &&
    ${GREP} '^base64_decode(const char \*str, void \*data)$' $(dirname "$srcdir/$ac_unique_file")/base64.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_base64_2_2],
    [test -f $(dirname "$srcdir/$ac_unique_file")/base64.c &&
    ${GREP} '^base64_decode(const char \*str, void \*data, int size)$' $(dirname "$srcdir/$ac_unique_file")/base64.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_base64_2_3],
    [test -f $(dirname "$srcdir/$ac_unique_file")/base64.c &&
    ${GREP} '^openvpn_base64_decode(const char \*str, void \*data, int size)$' $(dirname "$srcdir/$ac_unique_file")/base64.c >/dev/null])

AM_CONDITIONAL([IMPLEMENTED_tls_crypt_2_4],
    [test -f $(dirname "$srcdir/$ac_unique_file")/tls_crypt.c &&
    ! ${GREP} '^tls_crypt_v2_write_client_key_file(const char \*filename$' $(dirname "$srcdir/$ac_unique_file")/tls_crypt.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_tls_crypt_2_5],
    [test -f $(dirname "$srcdir/$ac_unique_file")/tls_crypt.c &&
    ${GREP} '^tls_crypt_v2_write_client_key_file(const char \*filename$' $(dirname "$srcdir/$ac_unique_file")/tls_crypt.c >/dev/null])

AM_CONDITIONAL([IMPLEMENTED_rfc4821], [false])

AM_CONDITIONAL([IMPLEMENTED_buffer_2_0],
    [test -f $(dirname "$srcdir/$ac_unique_file")/buffer.c &&
    ${GREP} '^char_class (const char c, const unsigned int flags)$' $(dirname "$srcdir/$ac_unique_file")/buffer.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_buffer_2_2],
    [test -f $(dirname "$srcdir/$ac_unique_file")/buffer.c &&
    ${GREP} '^char_class (const unsigned char c, const unsigned int flags)$' $(dirname "$srcdir/$ac_unique_file")/buffer.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_buffer_2_3],
    [test -f $(dirname "$srcdir/$ac_unique_file")/buffer.c &&
    ${GREP} '^buf_puts(struct buffer \*buf, const char \*str)$' $(dirname "$srcdir/$ac_unique_file")/buffer.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_buffer_2_4],
    [test -f $(dirname "$srcdir/$ac_unique_file")/buffer.c &&
    ${GREP} '^gc_addspecial(void \*addr, void(free_function)(void \*), struct gc_arena \*a)$' $(dirname "$srcdir/$ac_unique_file")/buffer.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_buffer_2_5],
    [test -f $(dirname "$srcdir/$ac_unique_file")/buffer.c &&
    ${GREP} '^buffer_write_file(const char \*filename, const struct buffer \*buf)$' $(dirname "$srcdir/$ac_unique_file")/buffer.c >/dev/null])

AM_CONDITIONAL([IMPLEMENTED_mtu_2_0],
    [test -f $(dirname "$srcdir/$ac_unique_file")/mtu.c &&
    ${GREP} '^frame_set_mtu_dynamic' $(dirname "$srcdir/$ac_unique_file")/mtu.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_mtu_2_4],
    [test -f $(dirname "$srcdir/$ac_unique_file")/mtu.c &&
    ${GREP} '^frame_init_mssfix' $(dirname "$srcdir/$ac_unique_file")/mtu.c >/dev/null])
AM_CONDITIONAL([IMPLEMENTED_mtu2], [false])
# #################### End Feature Implementations ############################

# ######################## Buildable Packages #################################
AM_CONDITIONAL([INTEGRATED_openvpn_2_0], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.0\.' >/dev/null])
AM_CONDITIONAL([INTEGRATED_openvpn_2_1], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.1\.' >/dev/null])
AM_CONDITIONAL([INTEGRATED_openvpn_2_2], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.2\.' >/dev/null])
AM_CONDITIONAL([INTEGRATED_openvpn_2_3], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.3\.' >/dev/null])
AM_CONDITIONAL([INTEGRATED_openvpn_2_4], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.4\.' >/dev/null])
AM_CONDITIONAL([INTEGRATED_openvpn_2_5], [expr "$PACKAGE_STRING" : 'OpenVPN 2\.5\.' >/dev/null])

AM_CONDITIONAL([INTEGRATED_ovpn_1_0], [expr "$PACKAGE_STRING" : 'OVPN 1\.0\.' >/dev/null])

AC_CONFIG_FILES(tests/integration/does-it-build/Makefile)
# ######################## End Buildable Packages #############################

# ####################### Feature Unit Tests ##################################
# Once a test is implemented for a feature, toggle UNIT_TESTED_{feature} to true
# Never remove or turn UNIT_TESTED_{feature} to false after it's turned true.
# Removing it would break old builds ("Makefile.am:xxx: UNIT_TESTED_{feature}
# does not appear in AM_CONDITIONAL") when the test branch is merged there,
# as would turning it false (unresolved symbols at link time).
# In the source tree, add the following to include a feature:
# In src/openvpn/Makefile.am
#
#   if UNIT_TESTED_feature
#    openvpn_SOURCES += feature.c feature.h
#   endif

AM_COND_IF([IMPLEMENTED_base64_2_0], [implemented=yes])
AM_COND_IF([IMPLEMENTED_base64_2_2], [implemented=yes])
AM_COND_IF([IMPLEMENTED_base64_2_3], [implemented=yes])
AS_IF([test "$implemented" = "yes"], [AC_CONFIG_FILES(tests/unit/base64/Makefile)])
AM_CONDITIONAL([UNIT_TESTED_base64], [test "$implemented" = "yes" && unset implemented])

AM_COND_IF([IMPLEMENTED_tls_crypt_2_4], [implemented=yes])
AM_COND_IF([IMPLEMENTED_tls_crypt_2_5], [implemented=yes])
#
# NOTE: It is wrong to not test the tls_crypt implementation if the current build
# configuration does not enable it. I am only demonstrating a straight-up port
# of a unit test from tests/unit_tests to tests/unit. This is the old test-suite
# behaviour, ie, if a feature is not used, it's not tested. If it's broken
# by a patch, the breakage would only be noticed by whoever builds it with the
# broken feature enable.
# The next commit demonstrates how the tests/unit framework tests all the
# implemented features, regardless if they are used or not in the build, in
# "maintainer
#
AS_IF([test "$implemented" = "yes"], [AC_CONFIG_FILES(tests/unit/tls_crypt/Makefile)])
AM_CONDITIONAL([UNIT_TESTED_tls_crypt], [test "$implemented" = "yes" && unset implemented])

AM_COND_IF([IMPLEMENTED_rfc4821], [implemented=yes])
AS_IF([test "$implemented" = "yes"], [AC_CONFIG_FILES(tests/unit/rfc4821/Makefile)])
AM_CONDITIONAL([UNIT_TESTED_rfc4821], [test "$implemented" = "yes" && unset implemented])

AM_COND_IF([IMPLEMENTED_buffer_2_0], [implemented=yes])
AM_COND_IF([IMPLEMENTED_buffer_2_2], [implemented=yes])
AM_COND_IF([IMPLEMENTED_buffer_2_3], [implemented=yes])
AM_COND_IF([IMPLEMENTED_buffer_2_4], [implemented=yes])
AM_COND_IF([IMPLEMENTED_buffer_2_5], [implemented=yes])
AS_IF([test "$implemented" = "yes"], [AC_CONFIG_FILES(tests/unit/buffer/Makefile)])
AM_CONDITIONAL([UNIT_TESTED_buffer], [test "$implemented" = "yes" && unset implemented])

AM_COND_IF([IMPLEMENTED_mtu_2_0], [implemented=yes])
AM_COND_IF([IMPLEMENTED_mtu_2_4], [implemented=yes])
AM_COND_IF([IMPLEMENTED_mtu2],    [implemented=yes])
AS_IF([test "$implemented" = "yes"], [AC_CONFIG_FILES(tests/unit/mtu/Makefile)])
AM_CONDITIONAL([UNIT_TESTED_mtu], [test "$implemented" = "yes" && unset implemented])
# ################### End Feature Unit Tests ##################################

AC_ARG_ENABLE(
     [unit-tests],
     [AS_HELP_STRING([--disable-unit-tests],
                     [Disables building and running the unit tests suite. By default, only
                     the package configuration is tested.])
AS_HELP_STRING([--enable-unit-tests=all],
                     [Enables the full-test suite.
                      Requires all possible dependencies to be installed
                      (even unused libraries), and tests all implemented code.
                      Mainly useful to the maintainers.])]
)

AM_CONDITIONAL([ENABLE_UNITTESTS], [test "${enable_unit_tests}" != "no"])
AM_CONDITIONAL([ENABLE_UNITTESTS_ALL], [test "${enable_unit_tests}" = "all"])
# Influential variables: preprocessor and compile flags for all tests.
AC_ARG_VAR([TEST_CPPFLAGS], [Preprocessor flags applied to all C unit tests])
AC_ARG_VAR([TEST_CFLAGS], [Compiler flags applied to all C unit tests])

AS_IF([test "${enable_unit_tests}" != "no"], [
    # Check if cmocka is available - needed for unit testing
    PKG_CHECK_MODULES(
            [CMOCKA], [cmocka],,
            [AC_MSG_ERROR([cmocka (required for unit testing) not found. Install it or --disable-unit-tests])]
    )

    AX_SEARCH_LIBS(MATH, [log2], [m])
])
AC_SUBST([MATH_LIBS])


AC_CONFIG_FILES([
	tests/Makefile
])

AC_OUTPUT
