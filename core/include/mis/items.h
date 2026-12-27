/* SPDX-License-Identifier: MIT */
#pragma once
#include <mis/mis.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Borrowed until callback return. NULL parent selects the root.
   NULL key denotes a list item, NULL value denotes a block (even empty).
   Feed node back as parent. End or invalid index returns zero. */
typedef struct mis_item {
    const void *node;
    const char *key, *value, *location, *op;
    uint32_t token;
} mis_item;
typedef int (*mis_item_at_fn)(mis_call*, const void*, size_t, mis_item*);
#ifdef __cplusplus
}
#endif
