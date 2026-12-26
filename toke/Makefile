#
#                     OpenBIOS - free your system!
#                             ( Utilities )
#
#  This program is part of a free implementation of the IEEE 1275-1994
#  Standard for Boot (Initialization Configuration) Firmware.
#
#  Copyright (C) 2001-2026 Stefan Reinauer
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

PROGRAM = toke

prefix ?= /usr/local
mandir ?= $(prefix)/share/man
CC      ?= gcc
STRIP	?= strip
INCLUDES = -I../shared

# Normal flags
CFLAGS  ?= -O2 -Wall -Werror #-Wextra
LDFLAGS ?=

# Coverage:
#CFLAGS  := $(CFLAGS) -fprofile-arcs -ftest-coverage
#LDFLAGS := $(LDFLAGS) -lgcov

# Debugging:
# CFLAGS  := $(CFLAGS) -g

# Objects and the program are built in BUILDDIR, or in this directory if
# it is empty.  The top level Makefile sets it from OBJDIR.
BUILDDIR ?=
O := $(if $(BUILDDIR),$(BUILDDIR:%/=%)/)

vpath %.c ../shared

OBJS = $(addprefix $(O), \
	clflags.o conditl.o devnode.o dictionary.o emit.o \
	errhandler.o flowcontrol.o macros.o nextfcode.o \
	parselocals.o scanner.o stack.o stream.o strsubvocab.o \
	ticvocab.o toke.o tokzesc.o tracesyms.o usersymbols.o \
	classcodes.o)

all: $(O)$(PROGRAM)

$(O)$(PROGRAM): $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)
	$(STRIP) $@

clean:
	rm -f $(OBJS) $(OBJS:.o=.d) $(O)$(PROGRAM) *~

documentation:: *.c *.h toke.doxygen
	@doxygen toke.doxygen

.PHONY: all clean

# Header dependencies, generated as a side effect of compiling
-include $(OBJS:.o=.d)

$(O)%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) -c $(CFLAGS) -MMD -MP $(INCLUDES) $< -o $@

install:
	mkdir -p $(DESTDIR)$(prefix)/bin $(DESTDIR)$(mandir)/man1
	cp $(O)$(PROGRAM) $(DESTDIR)$(prefix)/bin/$(PROGRAM)
	cp $(PROGRAM).1 $(DESTDIR)$(mandir)/man1/$(PROGRAM).1
