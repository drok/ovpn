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


if GIT_CHECKOUT
BUILT_SOURCES += config-version.h
CLEANFILES += config-version.h
endif

config-version.h:
	@CONFIGURE_GIT_REVISION="`GIT_DIR=\"$(top_srcdir)/.git\" $(GIT) rev-parse --symbolic-full-name HEAD`/`GIT_DIR=\"$(top_srcdir)/.git\" $(GIT) rev-parse --short=16 HEAD`"; \
		$(SED) "s#@CONFIGURE_GIT_REVISION[@]#$${CONFIGURE_GIT_REVISION}#g" "$(top_srcdir)/config-version.h.in" > config-version.h.tmp
	@if ! [ -f config-version.h ] || ! cmp -s config-version.h.tmp config-version.h; then \
		echo "replacing config-version.h"; \
		mv config-version.h.tmp config-version.h; \
	else \
		rm -f config-version.h.tmp; \
	fi
endif
