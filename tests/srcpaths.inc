
# Override default libs resulting from configure.ac
# In tests, all needed libraries must be specifically added to LDADD
LIBS =

if ENABLE_UNITTESTS_ALL

# Override $top_build_dir/config.h with local version so some defines can be
# specified as CPPFLAGS
BUILT_SOURCES = config.h
CLEANFILES = config.h
null =
space = $(null) #
config.h : $(top_builddir)/config.h Makefile
	$(SED) -r "/#define ($(subst $(space),|,$(strip $(mutators))))/d" $< >$@

endif
