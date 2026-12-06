/*
 * starter-configurable-adapter - test-config.c
 *
 * Unit tests for stca_internals_config_parse (XML + plugin wiring).
 *
 * Plugins stay loaded for the whole process: unloading/reloading a module
 * re-runs G_DEFINE_TYPE and aborts.
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <string.h>
#include <unistd.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gio/gio.h>

#include "internals.h"

#ifndef STCA_TEST_BUILDDIR
#error STCA_TEST_BUILDDIR must be defined
#endif

#ifndef STCA_TEST_SRCDIR
#error STCA_TEST_SRCDIR must be defined
#endif

typedef struct
{
  STCAContext ctx;
  gchar *config_path;
} ConfigFixture;

/* Process-wide plugin dir + table (modules stay open). */
static gchar *suite_plugin_dir;
static gchar *suite_tmpdir;
static GHashTable *suite_plugins;

static void
symlink_plugin (const gchar * plugin_dir, const gchar * rel_so,
		const gchar * name)
{
  gchar *src;
  gchar *dst;

  src = g_build_filename (STCA_TEST_BUILDDIR, rel_so, NULL);
  dst = g_build_filename (plugin_dir, name, NULL);
  g_assert_true (g_file_test (src, G_FILE_TEST_EXISTS));
  (void) g_unlink (dst);
  g_assert_cmpint (symlink (src, dst), ==, 0);
  g_free (src);
  g_free (dst);
}

static void
suite_plugins_init (void)
{
  STCAContext tmp;
  GError *error = NULL;

  if (suite_plugins != NULL)
    return;

  suite_tmpdir = g_dir_make_tmp ("stca-cfg-plug-XXXXXX", &error);
  g_assert_no_error (error);
  suite_plugin_dir = g_build_filename (suite_tmpdir, "plugins", NULL);
  g_assert_cmpint (g_mkdir (suite_plugin_dir, 0700), ==, 0);

  symlink_plugin (suite_plugin_dir,
		  "plugins/dummy/.libs/dummy.so", "dummy.so");

  memset (&tmp, 0, sizeof (tmp));
  stca_internals_context_initialize (&tmp);
  tmp.options.plugin_dir = g_strdup (suite_plugin_dir);
  g_assert_true (stca_internals_scan_plugins (&tmp, &error));
  g_assert_no_error (error);

  /* Steal the plugins table so modules survive finalize. */
  suite_plugins = tmp.plugins;
  tmp.plugins = g_hash_table_new_full (g_str_hash, g_str_equal, g_free,
				       g_object_unref);
  stca_internals_context_finalize (&tmp);
}

static void
fixture_setup (ConfigFixture * f, gconstpointer unused)
{
  (void) unused;
  memset (f, 0, sizeof (*f));
  suite_plugins_init ();

  stca_internals_context_initialize (&f->ctx);
  /* Share suite plugins (do not free on fixture teardown). */
  g_hash_table_unref (f->ctx.plugins);
  f->ctx.plugins = g_hash_table_ref (suite_plugins);

  f->config_path =
    g_build_filename (STCA_TEST_SRCDIR, "examples/dummy/dummy.stca.xml",
		      NULL);
  g_assert_true (g_file_test (f->config_path, G_FILE_TEST_EXISTS));
}

static void
fixture_teardown (ConfigFixture * f, gconstpointer unused)
{
  (void) unused;
  /* Detach shared plugins table before finalize. */
  if (f->ctx.plugins == suite_plugins)
    {
      g_hash_table_unref (f->ctx.plugins);
      f->ctx.plugins =
	g_hash_table_new_full (g_str_hash, g_str_equal, g_free,
			       g_object_unref);
    }
  stca_internals_context_finalize (&f->ctx);
  g_free (f->config_path);
}

static void
test_parse_dummy_example (ConfigFixture * f, gconstpointer unused)
{
  GError *error = NULL;

  (void) unused;
  g_assert_true (stca_internals_config_parse
		 (&f->ctx, f->config_path, &error));
  g_assert_no_error (error);
  g_assert_cmpstr (f->ctx.plugin_name, ==, "dummy");
  g_assert_nonnull (f->ctx.plugin);
  g_assert_cmpstr (f->ctx.options.listen_address, ==, "127.0.0.1");
  g_assert_cmpuint (f->ctx.options.listen_port, ==, 18080);
  g_assert_cmpstr (f->ctx.options.adapter_name, ==, "STCA:Dummy");
  g_assert_false (f->ctx.options.enable_http);
}

static void
test_parse_missing_plugin_element (ConfigFixture * f, gconstpointer unused)
{
  GError *error = NULL;
  gchar *path;
  const gchar *xml =
    "<?xml version=\"1.0\"?>\n"
    "<stca version=\"1\">\n"
    "  <global><listen-port>9</listen-port></global>\n" "</stca>\n";

  (void) unused;
  path = g_build_filename (suite_tmpdir, "no-plugin.xml", NULL);
  g_assert_true (g_file_set_contents (path, xml, -1, &error));
  g_assert_no_error (error);

  g_assert_false (stca_internals_config_parse (&f->ctx, path, &error));
  g_assert_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA);
  g_clear_error (&error);
  g_free (path);
}

static void
test_parse_unknown_plugin_name (ConfigFixture * f, gconstpointer unused)
{
  GError *error = NULL;
  gchar *path;
  const gchar *xml =
    "<?xml version=\"1.0\"?>\n"
    "<stca version=\"1\">\n"
    "  <global><listen-port>9</listen-port></global>\n"
    "  <plugin name=\"no-such-plugin\"/>\n" "</stca>\n";

  (void) unused;
  path = g_build_filename (suite_tmpdir, "bad-plugin.xml", NULL);
  g_assert_true (g_file_set_contents (path, xml, -1, &error));
  g_assert_no_error (error);

  g_assert_false (stca_internals_config_parse (&f->ctx, path, &error));
  g_assert_error (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND);
  g_clear_error (&error);
  g_free (path);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add ("/stca/config/parse-dummy", ConfigFixture, NULL,
	      fixture_setup, test_parse_dummy_example, fixture_teardown);
  g_test_add ("/stca/config/missing-plugin", ConfigFixture, NULL,
	      fixture_setup, test_parse_missing_plugin_element,
	      fixture_teardown);
  g_test_add ("/stca/config/unknown-plugin", ConfigFixture, NULL,
	      fixture_setup, test_parse_unknown_plugin_name,
	      fixture_teardown);
  return g_test_run ();
}
