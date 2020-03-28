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
#  You should have received a copy of the GNU General Public License
#  along with this program (see the file COPYING included with this
#  distribution); if not, write to the Free Software Foundation, Inc.,
#  59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

AUTOMAKE_OPTIONS = parallel-tests

MAINTAINERCLEANFILES = \
	$(srcdir)/Makefile.in

SUBDIRS =

if ENABLE_UNITTESTS

if UNIT_TESTED_base64
SUBDIRS += unit/base64
endif

if UNIT_TESTED_tls_crypt
SUBDIRS += unit/tls_crypt
endif

if UNIT_TESTED_rfc4821
SUBDIRS += unit/rfc4821
endif

if UNIT_TESTED_mtu
SUBDIRS += unit/mtu
endif

if UNIT_TESTED_buffer
SUBDIRS += unit/buffer
endif

SUBDIRS += integration/does-it-build

endif
