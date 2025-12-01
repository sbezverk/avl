#pragma once
/*
 * avl_private.h -- AVL tree prototypes
 */

/*
 * AVL tree wrapper
 */

#include <stdlib.h>

#include "avl_tree.h"

typedef int bool32_t;

#define FALSE 0
#define TRUE 1

typedef enum balance_type_ {
  LEFT_HEAVY = -1,
  BALANCED = 0,
  RIGHT_HEAVY = 1,
} balance_type;

bool32_t avl2_walk_internal(avl2_node_type *element, avl2_walker_type proc,
                            void *paramptr);

/*
 * Vectors used by avl_guts
 */
typedef avl2_node_type *(*avl_get_prev_type)(avl_tree_type *tree,
                                             avl2_node_type *top,
                                             avl2_node_type *node);
typedef avl2_node_type *(*avl_get_next_type)(avl_tree_type *tree,
                                             avl2_node_type *top,
                                             avl2_node_type *node,
                                             bool32_t equal_match);
typedef avl2_node_type *(*avl_search_type)(avl_tree_type *tree,
                                           avl2_node_type *node);
typedef avl2_node_type *(*avl_insert_type)(avl_tree_type *tree,
                                           avl2_node_type **top,
                                           avl2_node_type *new,
                                           bool32_t *balancing_needed);
typedef avl2_node_type *(*avl_delete_type)(avl_tree_type *tree,
                                           avl2_node_type **top,
                                           avl2_node_type *target,
                                           bool32_t *balancing_needed);
typedef bool32_t (*avl_walk_next_type)(avl_tree_type *tree, avl2_node_type *top,
                                       avl2_node_type *element,
                                       bool32_t equal_match,
                                       avl2_walker_type proc, void *paramptr);
typedef struct avl_vector_type_ {
  avl_get_prev_type avl_get_prev;
  avl_get_next_type avl_get_next;
  avl_search_type avl_search;
  avl_insert_type avl_insert;
  avl_delete_type avl_delete;
  avl_walk_next_type avl_walk_next;
} avl_vector_type;

extern avl_vector_type avl_vector[];

static inline int __attribute__((unused)) truncate_intptr_to_int(intptr_t arg) {
  return ((int)arg);
}

static inline int __attribute__((unused)) truncate_long_to_int(long arg) {
  return ((int)arg);
}
