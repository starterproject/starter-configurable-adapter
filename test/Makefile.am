#
# starter-configurable-adapter - test/Makefile.am
#
# Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

AM_CFLAGS = $(STCA_LIB_CFLAGS) -I$(top_srcdir)/include \
	-I$(top_srcdir)/include/starter/configurable-adapter \
	-I$(top_srcdir)/src \
	-DSTCA_TEST_SRCDIR=\"$(abs_top_srcdir)\" \
	-DSTCA_TEST_BUILDDIR=\"$(abs_top_builddir)\"
AM_LDFLAGS = $(STCA_LIB_LIBS) $(top_builddir)/lib/libstarter-configurable-adapter.la

TESTS = test-value test-merge test-config
check_PROGRAMS = $(TESTS)

SRC_INTERNALS_OBJS = \
	$(top_builddir)/src/starter_configurable_adapter-internals.o \
	$(top_builddir)/src/starter_configurable_adapter-plugin-entry.o \
	$(top_builddir)/src/starter_configurable_adapter-log.o

SRC_CONFIG_OBJS = \
	$(SRC_INTERNALS_OBJS) \
	$(top_builddir)/src/starter_configurable_adapter-config.o

test_value_SOURCES = test-value.c
test_value_CFLAGS = $(AM_CFLAGS)
test_value_LDADD = $(AM_LDFLAGS)

test_merge_SOURCES = test-merge.c
test_merge_CFLAGS = $(AM_CFLAGS)
test_merge_LDADD = $(SRC_INTERNALS_OBJS) $(AM_LDFLAGS)
test_merge_DEPENDENCIES = $(SRC_INTERNALS_OBJS)

test_config_SOURCES = test-config.c
test_config_CFLAGS = $(AM_CFLAGS)
test_config_LDADD = $(SRC_CONFIG_OBJS) $(AM_LDFLAGS)
test_config_DEPENDENCIES = $(SRC_CONFIG_OBJS) \
	$(top_builddir)/plugins/dummy/dummy.la

$(SRC_CONFIG_OBJS):
	$(MAKE) -C $(top_builddir)/src

$(top_builddir)/plugins/dummy/dummy.la:
	$(MAKE) -C $(top_builddir)/plugins/dummy
