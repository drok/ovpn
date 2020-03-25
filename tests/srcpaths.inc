# This is tests/srcpaths.inc
# The Source Tree structure is defined in configure.ac
# When the source tree is reorganized, add a new conditional define there
# and add a new set of paths here.

testlib_srcdir = $(top_srcdir)/tests/common

if TREE_VERSION_2_0
    openvpn_includedir = $(top_srcdir)/include
    openvpn_srcdir = $(top_srcdir)
endif

if TREE_VERSION_2_3
    openvpn_includedir = $(top_srcdir)/include
    openvpn_srcdir = $(top_srcdir)/src/openvpn
    compat_srcdir = $(top_srcdir)/src/compat
endif

if TREE_VERSION_FUTURE_EXAMPLE
    openvpn_includedir = $(top_srcdir)/new-path/to/include
    openvpn_srcdir = $(top_srcdir)/new-path/to/openvpn
    compat_srcdir = $(top_srcdir)/new-path/to/compat

    # New component paths should not be added retroactively to older
    # TREE_VERSION_*, where they did do not exist.
    # If a component is backported, then yes, add it retroactively, so the
    # corresponding unit tests can find the implementation.
    newcomponent_srcdir = $(top_srcdir)/src/where-is-the-new-component
endif

# Functionality/behaviour tests. Typically use the cmocka library for assertion checking.
TEST_EXTENSIONS = .test

# Build will be run with [valgrind --tool=memcheck](https://valgrind.org/docs/manual/mc-manual.html)
TEST_EXTENSIONS += .memcheck

MEMCHECK_LOG_COMPILER = $(VALGRIND)
MEMCHECK_LOG_FLAGS = --tool=memcheck \
	--error-exitcode=1 \
	--leak-check=yes \
	--undef-value-errors=yes \
	--track-origins=yes

memcheck_cflags = -O0 -ggdb3 -fno-inline
memcheck_cppflags = -DNO_CMOCKA_MEMCHECK

# The test is a configuration file. It will be run through a configuration checker (TODO: implement this testdriver)
TEST_EXTENSIONS += .conf

# Performance test. Check that the time complexity (O(n)) is acceptable. (TODO: implement this testdriver)
TEST_EXTENSIONS += .perf

# Override default libs resulting from configure.ac
# In tests, all needed libraries must be specifically added to LDADD
LIBS =
