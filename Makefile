#
#                     OpenBIOS - free your system!
#                             ( Utilities )
#
#  This program is part of a free implementation of the IEEE 1275-1994
#  Standard for Boot (Initialization Configuration) Firmware.
#
#  Copyright (C) 2006-2009 coresystems GmbH
#
#  This program is free software; you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation; version 2 of the License.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with this program; if not, write to the Free Software
#  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA, 02110-1301 USA
#

VERSION:=$(shell grep "^\#.*FCODE_UTILS_VERSION" < shared/version.h |cut -f2 -d\" )

# To build outside of the source tree, set OBJDIR to a build directory:
#   make OBJDIR=/tmp/fcode-utils-build
# The programs are then built in $(OBJDIR)/toke, $(OBJDIR)/detok,
# $(OBJDIR)/romheaders, $(OBJDIR)/macrom and $(OBJDIR)/sparcrom.
# Nothing is written to the source tree.
OBJDIR ?=
submake = $(MAKE) -C $(1) $(if $(OBJDIR),BUILDDIR=$(abspath $(OBJDIR))/$(1))
testopts = $(if $(OBJDIR),--builddir $(abspath $(OBJDIR)))

all:
	$(call submake,toke)
	$(call submake,detok)
	$(call submake,romheaders)
	$(call submake,macrom)
	$(call submake,sparcrom)

prefix ?= /usr/local
mandir ?= $(prefix)/share/man

install:
	$(call submake,toke) install
	$(call submake,detok) install
	$(call submake,romheaders) install
	$(call submake,macrom) install
	$(call submake,sparcrom) install
	mkdir -p $(DESTDIR)$(prefix)/bin $(DESTDIR)$(mandir)/man1
	cp scripts/dump-pci-rom $(DESTDIR)$(prefix)/bin/dump-pci-rom
	cp scripts/dump-pci-rom.1 $(DESTDIR)$(mandir)/man1/dump-pci-rom.1
	cp scripts/dump-mac-rom $(DESTDIR)$(prefix)/bin/dump-mac-rom
	cp scripts/dump-mac-rom.1 $(DESTDIR)$(mandir)/man1/dump-mac-rom.1
	cp scripts/dump-sparc-rom $(DESTDIR)$(prefix)/bin/dump-sparc-rom
	cp scripts/dump-sparc-rom.1 $(DESTDIR)$(mandir)/man1/dump-sparc-rom.1

clean:
	$(call submake,toke) clean
	$(call submake,detok) clean
	$(call submake,romheaders) clean
	$(call submake,macrom) clean
	$(call submake,sparcrom) clean

distclean: clean
	find . -name "*.gcda" -exec rm -f \{\} \;
	find . -name "*.gcno" -exec rm -f \{\} \;

check tests: all
	testsuite/run-tests.sh $(testopts)

# Regenerate the expected test results. Review the changes before committing!
update-tests: all
	testsuite/run-tests.sh $(testopts) --update

# lcov required for html reports
coverage:
	@testsuite/GenCoverage . fcode-suite-$(VERSION) "FCode suite $(VERSION)"
	@testsuite/GenCoverage toke toke-$(VERSION) "Toke $(VERSION)"

.PHONY: all install clean distclean check tests update-tests coverage

