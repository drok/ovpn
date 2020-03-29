# Integration build flavors. Each flavor can be tested by a different
# runner/log_compiler, defined as {FLAVOR}_LOG_COMPILER in a subdir from here

# Multi Server-only
TEST_EXTENSIONS = .server

# Multi Server/client combination
TEST_EXTENSIONS += .combo

# Multi Client-only
TEST_EXTENSIONS += .client

# Non-Multi build
TEST_EXTENSIONS += .p2p

# Utility build (standalone key generators, etc)
TEST_EXTENSIONS += .util

if ENABLE_UNITTESTS_ALL

# Use the package's config-version.h from the top-build directory.
BUILT_SOURCES += config-version.h
CLEANFILES += config-version.h

config-version.h : $(top_builddir)/config-version.h
	$(LN_S) $< $@

endif
