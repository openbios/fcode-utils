#
#                     OpenBIOS - free your system!
#                             ( Utilities )
#
#  This program is part of a free implementation of the IEEE 1275-1994
#  Standard for Boot (Initialization Configuration) Firmware.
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

PROGRAM = sparcrom

prefix  ?= /usr/local
mandir  ?= $(prefix)/share/man

CC	 ?= gcc
STRIP    ?= strip
CFLAGS   ?= -O2 -Wall -Werror -Wextra
LDFLAGS  ?=
INCLUDES = -I../shared

BUILDDIR ?=
O := $(if $(BUILDDIR),$(BUILDDIR:%/=%)/)

OBJS = $(addprefix $(O), sparcrom.o lzw.o obmd.o)

all: $(O)$(PROGRAM)

$(O)$(PROGRAM): $(OBJS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)
	$(STRIP) $@

clean:
	rm -f $(OBJS) $(OBJS:.o=.d) $(O)$(PROGRAM) *~

.PHONY: all clean

-include $(OBJS:.o=.d)

$(O)%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) -c $(CFLAGS) -MMD -MP $(INCLUDES) $< -o $@

install:
	mkdir -p $(DESTDIR)$(prefix)/bin $(DESTDIR)$(mandir)/man1
	cp $(O)$(PROGRAM) $(DESTDIR)$(prefix)/bin/$(PROGRAM)
	cp $(PROGRAM).1 $(DESTDIR)$(mandir)/man1/$(PROGRAM).1
