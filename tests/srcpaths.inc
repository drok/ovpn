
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
