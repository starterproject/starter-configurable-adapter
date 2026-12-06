/*
 * starter-configurable-adapter - test-value.c
 *
 * Unit tests for STCAValue helpers and access string encoding.
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <glib.h>

#include "starter/configurable-adapter/plugin.h"

static void
test_value_new_copy_free (void)
{
  STCAValue *v;
  STCAValue *c;

  v = stca_value_new (21.5, STCA_ACCESS_READ | STCA_ACCESS_WRITE);
  g_assert_nonnull (v);
  g_assert_cmpfloat (v->value, ==, 21.5);
  g_assert_cmpuint (v->access, ==, STCA_ACCESS_READ | STCA_ACCESS_WRITE);

  c = stca_value_copy (v);
  g_assert_nonnull (c);
  g_assert_true (c != v);
  g_assert_cmpfloat (c->value, ==, v->value);
  g_assert_cmpuint (c->access, ==, v->access);

  stca_value_free (v);
  stca_value_free (c);
}

static void
test_access_to_string (void)
{
  g_assert_cmpstr (stca_access_to_string (0), ==, "");
  g_assert_cmpstr (stca_access_to_string (STCA_ACCESS_READ), ==, "r");
  g_assert_cmpstr (stca_access_to_string (STCA_ACCESS_WRITE), ==, "w");
  g_assert_cmpstr (stca_access_to_string
		   (STCA_ACCESS_READ | STCA_ACCESS_WRITE), ==, "rw");
}

static void
test_plugin_info (void)
{
  STCAPluginInfo *info;

  info = stca_plugin_info_new ("dummy", "0.1.0");
  g_assert_nonnull (info);
  g_assert_cmpstr (stca_plugin_info_get_name (info), ==, "dummy");
  g_assert_cmpstr (stca_plugin_info_get_version (info), ==, "0.1.0");
  g_object_unref (info);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/stca/value/new-copy-free", test_value_new_copy_free);
  g_test_add_func ("/stca/value/access-to-string", test_access_to_string);
  g_test_add_func ("/stca/plugin-info/new", test_plugin_info);
  return g_test_run ();
}
