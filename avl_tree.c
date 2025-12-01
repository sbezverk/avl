/*
 * avl_tree.c -- Optimized AVL tree
 */

#include "avl_tree.h"
#include "avl_private.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * avl_tree_init
 *
 * Caller should malloc tree
 */
avl_tree_type *avl2_init(avl_tree_type *tree, avl2_compare_type avl_compare,
                         avl_option_type avl_option) {
  uintptr_t tmp;

  if (!tree || !avl_compare) {
    return (NULL);
  }

  tmp = ((uintptr_t)avl_compare);
  if (tmp > 0 && tmp < ((uintptr_t)AVL_COMPARE_MAX)) {
    tree->avl_key = truncate_intptr_to_int(tmp);
    tree->avl_compare = NULL;
  } else {
    tree->avl_key = 0;
    tree->avl_compare = avl_compare;
  }
  tree->root = NULL;

  return (tree);
}

static void avl_destroy_internal(avl2_node_type **node,
                                 avl_del_type user_del_fptr,
                                 avl_tree_type *tree) {
  avl2_node_type *temp_node;
  if (!(*node)) {
    return;
  }
  temp_node = *node;
  avl_destroy_internal(&(temp_node->left), user_del_fptr, tree);
  avl_destroy_internal(&(temp_node->right), user_del_fptr, tree);

  // Unlink the node from its parent before freeing it.
  *node = NULL;
  if (user_del_fptr != NULL) {
    (*user_del_fptr)(temp_node, tree);
  } else { // shouldn't free the node if the caller has provided a function to
           // clean up
    free(temp_node);
  }
}

void avl2_destroy(avl_tree_type *tree, avl_del_type user_del_fptr) {
  avl_destroy_internal(&(tree->root), user_del_fptr, tree);
  tree->root = NULL;
}

avl2_node_type *avl2_get_first(avl_tree_type *tree) {
  avl2_node_type *top = tree->root;

  if (!top) {
    return (NULL);
  }

  while (top->left) { /* Leftmost node is least */
    top = top->left;
  }

  return (top);
}

avl2_node_type *avl2_get_last(avl_tree_type *tree) {
  avl2_node_type *top = tree->root;

  if (top == NULL) {
    return (NULL);
  }

  while (top->right) { /* Rightmost node is greatest */
    top = top->right;
  }

  return (top);
}

avl2_node_type *avl2_get_prev(avl_tree_type *tree, avl2_node_type *node) {
  if (!tree) {
    return (NULL);
  }

  return (avl_vector[tree->avl_key].avl_get_prev(tree, tree->root, node));
}

avl2_node_type *avl2_get_next(avl_tree_type *tree, avl2_node_type *node) {
  if (!tree) {
    return (NULL);
  }
  return (
      avl_vector[tree->avl_key].avl_get_next(tree, tree->root, node, FALSE));
}

avl2_node_type *avl2_get_greater_equal(avl_tree_type *tree,
                                       avl2_node_type *node) {
  if (!tree) {
    return (NULL);
  }

  return (avl_vector[tree->avl_key].avl_get_next(tree, tree->root, node, TRUE));
}

avl2_node_type *avl2_search(avl_tree_type *tree, avl2_node_type *node) {
  if (!tree) {
    return (NULL);
  }

  return (avl_vector[tree->avl_key].avl_search(tree, node));
}

avl2_node_type *avl2_insert(avl_tree_type *tree, avl2_node_type *node) {
  bool32_t balancing_needed;

  if (!tree) {
    return (NULL);
  }
  return (avl_vector[tree->avl_key].avl_insert(tree, &tree->root, node,
                                               &balancing_needed));
}

avl2_node_type *avl2_delete(avl_tree_type *tree, avl2_node_type *node) {
  bool32_t balancing_needed;

  if (!tree) {
    return (NULL);
  }
  return (avl_vector[tree->avl_key].avl_delete(tree, &tree->root, node,
                                               &balancing_needed));
}

bool32_t avl2_walk_internal(avl2_node_type *element, avl2_walker_type proc,
                            void *paramptr) {
  if (element == NULL) {
    return (TRUE);
  }

  if (element->left) {
    if (!avl2_walk_internal(element->left, proc, paramptr)) {
      return (FALSE);
    }
  }

  if (!(*proc)(element, paramptr)) {
    return (FALSE);
  }

  if (element->right) {
    if (!avl2_walk_internal(element->right, proc, paramptr)) {
      return (FALSE);
    }
  }

  return (TRUE);
}

bool32_t avl2_walk(avl_tree_type *tree, avl2_walker_type proc, void *paramptr) {
  return (avl2_walk_internal(tree->root, proc, paramptr));
}

bool32_t avl2_walk_next(avl_tree_type *tree, avl2_node_type *node,
                        avl2_walker_type proc, void *paramptr) {
  return (avl_vector[tree->avl_key].avl_walk_next(tree, tree->root, node, FALSE,
                                                  proc, paramptr));
}

bool32_t avl2_walk_greater_equal(avl_tree_type *tree, avl2_node_type *node,
                                 avl2_walker_type proc, void *paramptr) {
  return (avl_vector[tree->avl_key].avl_walk_next(tree, tree->root, node, TRUE,
                                                  proc, paramptr));
}

static char *avl2_balance_string(balance_type balance) {
  switch (balance) {
  case LEFT_HEAVY:
    return ("Left heavy");
  case BALANCED:
    return ("Balanced");
  case RIGHT_HEAVY:
    return ("Right heavy");
  default:
    return ("Confused");
  }
}

void avl2_show(avl_tree_type *tree) {
  avl2_node_type *top = tree->root;
  avl2_node_type *curr;

  fprintf(stderr, "Node     Left     Right    Balance\n\n");
  curr = avl2_get_first(tree);
  for (; curr;
       curr = avl_vector[tree->avl_key].avl_get_next(tree, top, curr, FALSE)) {
    fprintf(stderr, "%8p %8p %8p %s\n", curr, curr->left, curr->right,
            avl2_balance_string(curr->balance));
  }
}

unsigned int avl2_get_size(avl_tree_type *tree) {
  avl2_node_type *top = tree->root;
  avl2_node_type *curr;
  unsigned int count_nodes;

  for (count_nodes = 0, curr = avl2_get_first(tree); curr != NULL;
       count_nodes++,
      curr = avl_vector[tree->avl_key].avl_get_next(tree, top, curr, FALSE))
    ;

  return (count_nodes);
}
