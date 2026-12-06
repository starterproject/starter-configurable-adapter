/*
 * starter-configurable-adapter - test-merge.c
 *
 * Unit tests for adapter value store merge / write / writability.
 *
 * Copyright (C) 2026 Christian Brunello <brncrs@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <string.h>
#include <glib.h>
#include <gio/gio.h>

#include "internals.h"

static GHashTable *
batch_new (void)
{
  return g_hash_table_new_full (g_str_hash, g_str_equal, g_free,
				(GDestroyNotify) stca_value_free);
}

static void
batch_put (GHashTable * batch, const gchar * key, gdouble value, guint access)
{
  g_hash_table_insert (batch, g_strdup (key), stca_value_new (value, access));
}

static void
test_merge_insert_and_change (void)
{
  STCAContext ctx;
  GHashTable *batch;
  GHashTable *changed;
  STCAValue *stored;

  memset (&ctx, 0, sizeof (ctx));
  stca_internals_context_initialize (&ctx);

  batch = batch_new ();
  batch_put (batch, "temperature", 21.5, STCA_ACCESS_READ);
  batch_put (batch, "setpoint", 22.0, STCA_ACCESS_READ | STCA_ACCESS_WRITE);

  changed = stca_context_merge_values (&ctx, batch);
  g_assert_nonnull (changed);
  g_assert_cmpuint (g_hash_table_size (changed), ==, 2);
  g_hash_table_unref (changed);
  g_hash_table_unref (batch);

  stored = g_hash_table_lookup (ctx.values, "temperature");
  g_assert_nonnull (stored);
  g_assert_cmpfloat (stored->value, ==, 21.5);

  /* Same numbers → no change set. */
  batch = batch_new ();
  batch_put (batch, "temperature", 21.5, STCA_ACCESS_READ);
  batch_put (batch, "setpoint", 22.0, STCA_ACCESS_READ | STCA_ACCESS_WRITE);
  changed = stca_context_merge_values (&ctx, batch);
  g_assert_null (changed);
  g_hash_table_unref (batch);

  /* One key changes. */
  batch = batch_new ();
  batch_put (batch, "temperature", 21.6, STCA_ACCESS_READ);
  batch_put (batch, "setpoint", 22.0, STCA_ACCESS_READ | STCA_ACCESS_WRITE);
  changed = stca_context_merge_values (&ctx, batch);
  g_assert_nonnull (changed);
  g_assert_cmpuint (g_hash_table_size (changed), ==, 1);
  g_assert_true (g_hash_table_contains (changed, "temperature"));
  g_hash_table_unref (changed);
  g_hash_table_unref (batch);

  stca_internals_context_finalize (&ctx);
}

static void
test_apply_writes_and_writable (void)
{
  STCAContext ctx;
  GHashTable *batch;
  GHashTable *numbers;
  GHashTable *changed;
  GError *error = NULL;
  gdouble *boxed;
  STCAValue *stored;

  memset (&ctx, 0, sizeof (ctx));
  stca_internals_context_initialize (&ctx);

  batch = batch_new ();
  batch_put (batch, "temperature", 21.5, STCA_ACCESS_READ);
  batch_put (batch, "setpoint", 22.0, STCA_ACCESS_READ | STCA_ACCESS_WRITE);
  changed = stca_context_merge_values (&ctx, batch);
  g_assert_nonnull (changed);
  g_hash_table_unref (changed);
  g_hash_table_unref (batch);

  g_assert_false (stca_context_key_is_writable (&ctx, "temperature", &error));
  g_assert_error (error, G_IO_ERROR, G_IO_ERROR_PERMISSION_DENIED);
  g_clear_error (&error);

  g_assert_false (stca_context_key_is_writable (&ctx, "missing", &error));
  g_assert_error (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND);
  g_clear_error (&error);

  g_assert_true (stca_context_key_is_writable (&ctx, "setpoint", &error));
  g_assert_no_error (error);

  numbers = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
  boxed = g_new (gdouble, 1);
  *boxed = 23.5;
  g_hash_table_insert (numbers, g_strdup ("setpoint"), boxed);

  changed = stca_context_apply_writes (&ctx, numbers);
  g_assert_nonnull (changed);
  g_assert_cmpuint (g_hash_table_size (changed), ==, 1);
  stored = g_hash_table_lookup (ctx.values, "setpoint");
  g_assert_nonnull (stored);
  g_assert_cmpfloat (stored->value, ==, 23.5);
  g_hash_table_unref (changed);

  /* Same write again → no change. */
  changed = stca_context_apply_writes (&ctx, numbers);
  g_assert_null (changed);
  g_hash_table_unref (numbers);

  stca_internals_context_finalize (&ctx);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/stca/merge/insert-and-change",
		   test_merge_insert_and_change);
  g_test_add_func ("/stca/merge/writes-and-writable",
		   test_apply_writes_and_writable);
  return g_test_run ();
}
