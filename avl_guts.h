#pragma once
/*
 * avl_guts.h -- AVL tree helper
 */

/*
 * Integer AVL tree support
 */

#include "avl_private.h"
#include "avl_tree.h"

/*
 * avl_subtree_get_first
 *
 * Return the least node in the tree, or NULL if there is no tree.
 */
static inline avl2_node_type *avl_subtree_get_first(avl2_node_type *top) {
  if (!top) {
    return (NULL);
  }

  while (top->left) { /* Leftmost node is least */
    top = top->left;
  }

  return (top);
}

/*
 * avl_subtree_get_last
 *
 * Return the greatest node in the tree, or NULL if there is no tree.
 */
static inline avl2_node_type *avl_subtree_get_last(avl2_node_type *top) {
  if (!top) {
    return (NULL);
  }

  while (top->right) { /* Rightmost node is greatest */
    top = top->right;
  }

  return (top);
}

/*
 * avl_balance_left_after_insert - avl_insert() helper
 *
 */
static inline void avl_balance_left_after_insert(avl2_node_type **node,
                                                 bool32_t *balancing_needed) {
  avl2_node_type *left, *right;

  /*
   * Node was left heavy, need to rebalance.
   */
  left = (*node)->left;

  /*
   * Single LL rotation.
   */
  if (left->balance == LEFT_HEAVY) {
    (*node)->left = left->right;
    left->right = *node;
    (*node)->balance = BALANCED;
    *node = left;
  } else {
    /*
     * Double LR rotation
     */
    if ((right = left->right) != NULL) {
      left->right = right->left;
      right->left = left;
      (*node)->left = right->right;
      right->right = *node;
      (*node)->balance =
          (right->balance == LEFT_HEAVY) ? RIGHT_HEAVY : BALANCED;
      left->balance = (right->balance == RIGHT_HEAVY) ? LEFT_HEAVY : BALANCED;
      *node = right;
    }
  }
  (*node)->balance = BALANCED;
  *balancing_needed = FALSE;
}

/*
 * avl_balance_right_after_insert - avl_insert() helper
 */
static inline void avl_balance_right_after_insert(avl2_node_type **node,
                                                  bool32_t *balancing_needed) {
  avl2_node_type *left, *right;

  /*
   * Node was right heavy, now needs rebalancing.
   */
  right = (*node)->right;

  /*
   * Single RR rotation.
   */
  if (right->balance == RIGHT_HEAVY) {
    (*node)->right = right->left;
    right->left = *node;
    (*node)->balance = BALANCED;
    *node = right;
  } else {
    /*
     * Double RL rotation.
     */
    if ((left = right->left) != NULL) {
      right->left = left->right;
      left->right = right;
      (*node)->right = left->left;
      left->left = *node;
      (*node)->balance = (left->balance == RIGHT_HEAVY) ? LEFT_HEAVY : BALANCED;
      right->balance = (left->balance == LEFT_HEAVY) ? RIGHT_HEAVY : BALANCED;
      *node = left;
    }
  }
  (*node)->balance = BALANCED;
  *balancing_needed = FALSE;
}

/*
 * avl_balance_left_after_delete - avl_delete() helper
 *
 * Called when we've just deleted an element from the left subtree, and
 * we may want to balance by moving nodes to the left.
 */
static inline void avl_balance_left_after_delete(avl2_node_type **element,
                                                 bool32_t *balancing_needed) {
  avl2_node_type *left, *right;

  switch ((*element)->balance) {
  case LEFT_HEAVY:
    (*element)->balance = BALANCED;
    break;
  case BALANCED:
    (*element)->balance = RIGHT_HEAVY;
    *balancing_needed = FALSE;
    break;
  case RIGHT_HEAVY:
    right = (*element)->right;

#ifdef BOGUS
    /*
     * This can't possibly happen.  How can the depth of the right
     * subtree be greater than the left subtree if the right subtree
     * is NULL?
     */
    if (!right) {
      *balancing_needed = FALSE;
      return;
    }
#endif

    if (right->balance >= BALANCED) { /* BALANCED or RIGHT_HEAVY */
      /*
       * Single rotation.
       */
      (*element)->right = right->left;
      right->left = *element;
      if (right->balance == BALANCED) {
        /* (*element)->balance = RIGHT_HEAVY; */
        right->balance = LEFT_HEAVY;
        *balancing_needed = FALSE;
      } else { /* right->balance == RIGHT_HEAVY */
        (*element)->balance = BALANCED;
        right->balance = BALANCED;
      }
      *element = right;
    } else { /* LEFT_HEAVY */
      /*
       * Double rotation.
       */
      left = right->left;
      right->left = left->right;
      left->right = right;
      (*element)->right = left->left;
      left->left = *element;
      (*element)->balance =
          (left->balance == RIGHT_HEAVY) ? LEFT_HEAVY : BALANCED;
      right->balance = (left->balance == LEFT_HEAVY) ? RIGHT_HEAVY : BALANCED;
      *element = left;
      left->balance = BALANCED;
    }
    break;
  default:
    break;
  }
}

/*
 * avl_balance_right_after_delete - avl_delete() helper
 *
 * Called when we've just deleted an element from the right hand
 * subtree, and we may want to balance by moving nodes to the left.
 */
static inline void avl_balance_right_after_delete(avl2_node_type **element,
                                                  bool32_t *balancing_needed) {
  avl2_node_type *left, *right;

  switch ((*element)->balance) {
  case RIGHT_HEAVY:
    (*element)->balance = BALANCED;
    break;
  case BALANCED:
    (*element)->balance = LEFT_HEAVY;
    *balancing_needed = FALSE;
    break;
  case LEFT_HEAVY:
    left = (*element)->left;

#ifdef BOGUS
    if (!left) {
      *balancing_needed = FALSE;
      return;
    }
#endif

    /*
     * Single rotation.
     */
    if (left->balance <= BALANCED) { /* BALANCED or LEFT_HEAVY */
      (*element)->left = left->right;
      left->right = *element;
      if (left->balance == BALANCED) {
        /* (*element)->balance = LEFT_HEAVY; */
        left->balance = RIGHT_HEAVY;
        *balancing_needed = FALSE;
      } else { /* left->balanced == LEFT_HEAVY */
        (*element)->balance = BALANCED;
        left->balance = BALANCED;
      }
      *element = left;
    } else { /* RIGHT_HEAVY */
      /*
       * Double rotation.
       */
      right = left->right;
      left->right = right->left;
      right->left = left;
      (*element)->left = right->right;
      right->right = *element;
      (*element)->balance =
          (right->balance == LEFT_HEAVY) ? RIGHT_HEAVY : BALANCED;
      left->balance = (right->balance == RIGHT_HEAVY) ? LEFT_HEAVY : BALANCED;
      *element = right;
      right->balance = BALANCED;
    }
    break;
  default:
    break;
  }
}

/*
 * avl_delete_replacement - avl_delete() helper
 *
 * We've deleted one node, and it has both left and right children.
 * Scroll down and find the maximum child less than the deleted node.
 * Return the node that we extracted.
 */
static avl2_node_type *avl_delete_replacement(avl2_node_type **link,
                                              bool32_t *balancing_needed) {
  avl2_node_type *retnode;

  if ((*link)->right) {
    retnode = avl_delete_replacement(&(*link)->right, balancing_needed);
    if (*balancing_needed) {
      avl_balance_right_after_delete(link, balancing_needed);
    }
  } else {
    retnode = *link;
    *link = (*link)->left;
    *balancing_needed = TRUE;
  }

  return (retnode);
}

#define AVL_GUTS(AVL_GUTS_NAME, AVL_GUTS_COMPARE)                              \
                                                                               \
  static avl2_node_type *AVL_GUTS_NAME##_avl_get_prev(                         \
      avl_tree_type *tree, avl2_node_type *top, avl2_node_type *element) {     \
    avl2_node_type *subtree;                                                   \
    int compare_result;                                                        \
                                                                               \
    if (top == NULL) {                                                         \
      return (NULL);                                                           \
    }                                                                          \
                                                                               \
    compare_result = AVL_GUTS_COMPARE(tree, top, element);                     \
    if (compare_result < 0) {                                                  \
      /*                                                                       \
       * If top < element, then the left subtree is uninteresting.             \
       * Search for the previous element from the right subtree. If            \
       * it's non-NULL, then it's greater than top, so return that.            \
       * Otherwise, return top.                                                \
       */                                                                      \
      subtree = AVL_GUTS_NAME##_avl_get_prev(tree, top->right, element);       \
      return (subtree ? subtree : top);                                        \
    } else if (compare_result > 0) {                                           \
      /*                                                                       \
       * If top > element, then there can be nothing less than element         \
       * in the right subtree, AND top is uninteresting.                       \
       */                                                                      \
      return (AVL_GUTS_NAME##_avl_get_prev(tree, top->left, element));         \
    } else {                                                                   \
      /*                                                                       \
       * Return the greatest member of the left subtree                        \
       */                                                                      \
      return (avl_subtree_get_last(top->left));                                \
    }                                                                          \
  }                                                                            \
                                                                               \
  static avl2_node_type *AVL_GUTS_NAME##_avl_get_next(                         \
      avl_tree_type *tree, avl2_node_type *top, avl2_node_type *element,       \
      bool32_t equal_match) {                                                  \
                                                                               \
    avl2_node_type *subtree;                                                   \
    int compare_result;                                                        \
                                                                               \
    if (!top) {                                                                \
      return (NULL);                                                           \
    }                                                                          \
                                                                               \
    compare_result = AVL_GUTS_COMPARE(tree, top, element);                     \
    if (compare_result < 0) {                                                  \
      /*                                                                       \
       * If top < element, then there can be nothing greater than              \
       * element in the left subtree, AND top is uninteresting.                \
       */                                                                      \
      return (AVL_GUTS_NAME##_avl_get_next(tree, top->right, element,          \
                                           equal_match));                      \
    } else if (compare_result > 0) {                                           \
      /*                                                                       \
       * If top > element, then the right subtree is uninteresting.            \
       * Get the next least next element from the left subtree.  If            \
       * it's non-NULL, then it's less than top, so return that.               \
       * Otherwise, return top.                                                \
       */                                                                      \
      subtree =                                                                \
          AVL_GUTS_NAME##_avl_get_next(tree, top->left, element, equal_match); \
      return (subtree ? subtree : top);                                        \
    } else {                                                                   \
      if (equal_match) {                                                       \
        return (top);                                                          \
      } else { /* Return the least member of the */                            \
        return (avl_subtree_get_first(top->right)); /* right subtree */        \
      }                                                                        \
    }                                                                          \
                                                                               \
    return (NULL);                                                             \
  }                                                                            \
                                                                               \
  static bool32_t AVL_GUTS_NAME##_avl_walk_next(                               \
      avl_tree_type *tree, avl2_node_type *top, avl2_node_type *element,       \
      bool32_t equal_match, avl2_walker_type proc, void *paramptr) {           \
    int compare_result;                                                        \
                                                                               \
    if (!top) {                                                                \
      return (TRUE);                                                           \
    }                                                                          \
                                                                               \
    compare_result = AVL_GUTS_COMPARE(tree, top, element);                     \
    if (compare_result < 0) {                                                  \
      /*                                                                       \
       * If top < element, then there can be nothing greater than              \
       * element in the left subtree, AND top is uninteresting.                \
       */                                                                      \
      return (AVL_GUTS_NAME##_avl_walk_next(tree, top->right, element,         \
                                            equal_match, proc, paramptr));     \
    } else if (compare_result > 0) {                                           \
      /*                                                                       \
       * If top > element, then the right subtree is uninteresting.            \
       * Get the next least next element from the left subtree.  If            \
       * it's non-NULL, then it's less than top, so return that.               \
       * Otherwise, return top.                                                \
       */                                                                      \
      if (!AVL_GUTS_NAME##_avl_walk_next(tree, top->left, element,             \
                                         equal_match, proc, paramptr)) {       \
        return (FALSE);                                                        \
      }                                                                        \
      if (!(*proc)(top, paramptr)) {                                           \
        return (FALSE);                                                        \
      }                                                                        \
      return (avl2_walk_internal(top->right, proc, paramptr));                 \
    } else {                                                                   \
      if (equal_match) {                                                       \
        if (!(*proc)(top, paramptr)) {                                         \
          return (FALSE);                                                      \
        }                                                                      \
      }                                                                        \
      return (avl2_walk_internal(top->right, proc, paramptr));                 \
    }                                                                          \
  }                                                                            \
                                                                               \
  static avl2_node_type *AVL_GUTS_NAME##_avl_search(avl_tree_type *tree,       \
                                                    avl2_node_type *goal) {    \
    int compare_result;                                                        \
    avl2_node_type *top = tree->root;                                          \
                                                                               \
    while (TRUE) {                                                             \
      if (!top) {                                                              \
        return (NULL);                                                         \
      }                                                                        \
                                                                               \
      compare_result = AVL_GUTS_COMPARE(tree, top, goal);                      \
      if (compare_result < 0) {        /* top < goal */                        \
        top = top->right;              /* Search right */                      \
      } else if (compare_result > 0) { /* top > goal */                        \
        top = top->left;               /* Search left */                       \
      } else {                                                                 \
        return (top); /* Found it */                                           \
      }                                                                        \
    }                                                                          \
                                                                               \
    return (NULL);                                                             \
  }                                                                            \
                                                                               \
  static avl2_node_type *AVL_GUTS_NAME##_avl_insert(                           \
      avl_tree_type *tree, avl2_node_type **top, avl2_node_type *new,          \
      bool32_t *balancing_needed)                                              \
                                                                               \
  {                                                                            \
    /* avl2_node_type *left, *right; */                                        \
    avl2_node_type *return_node = NULL;                                        \
    int compare_result;                                                        \
                                                                               \
    /* Initialize the search variables */                                      \
                                                                               \
    if (!*top) {                                                               \
      /* new element - insert it here */                                       \
      *balancing_needed = TRUE;                                                \
      *top = new;                                                              \
      new->left = NULL;                                                        \
      new->right = NULL;                                                       \
      new->balance = BALANCED;                                                 \
      return (new);                                                            \
    }                                                                          \
                                                                               \
    compare_result = AVL_GUTS_COMPARE(tree, new, *top);                        \
    if (compare_result < 0) {                                                  \
      /*                                                                       \
       * Walk left.                                                            \
       */                                                                      \
      return_node = AVL_GUTS_NAME##_avl_insert(tree, &(*top)->left, new,       \
                                               balancing_needed);              \
      if (*balancing_needed) {                                                 \
        switch ((*top)->balance) {                                             \
        case RIGHT_HEAVY:                                                      \
          /*                                                                   \
           * Node was right heavy, now is balanced.                            \
           */                                                                  \
          (*top)->balance = BALANCED;                                          \
          *balancing_needed = FALSE;                                           \
          break;                                                               \
        case BALANCED:                                                         \
          /*                                                                   \
           * Node was balanced, now is left heavy.                             \
           */                                                                  \
          (*top)->balance = LEFT_HEAVY;                                        \
          break;                                                               \
        case LEFT_HEAVY:                                                       \
          avl_balance_left_after_insert(top, balancing_needed);                \
          break;                                                               \
        default:                                                               \
          break;                                                               \
        }                                                                      \
      }                                                                        \
    } else if (compare_result > 0) {                                           \
      /*                                                                       \
       * Walk right.                                                           \
       */                                                                      \
      return_node = AVL_GUTS_NAME##_avl_insert(tree, &(*top)->right, new,      \
                                               balancing_needed);              \
      if (*balancing_needed) {                                                 \
        switch ((*top)->balance) {                                             \
        case LEFT_HEAVY:                                                       \
          /*                                                                   \
           * Node was left heavy, is now balanced.                             \
           */                                                                  \
          (*top)->balance = BALANCED;                                          \
          *balancing_needed = FALSE;                                           \
          break;                                                               \
        case BALANCED:                                                         \
          /*                                                                   \
           * Node was balanced, is now right heavy.                            \
           */                                                                  \
          (*top)->balance = RIGHT_HEAVY;                                       \
          break;                                                               \
        case RIGHT_HEAVY:                                                      \
          avl_balance_right_after_insert(top, balancing_needed);               \
          break;                                                               \
        default:                                                               \
          break;                                                               \
        }                                                                      \
      }                                                                        \
    } else {                                                                   \
      /*                                                                       \
       * Found existing entry.                                                 \
       */                                                                      \
      return_node = NULL;                                                      \
      *balancing_needed = FALSE;                                               \
    }                                                                          \
                                                                               \
    return (return_node);                                                      \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * avl_delete_internal - avl_delete() helper                                 \
   *                                                                           \
   * Delete the target node from database, and rebalance tree if               \
   * necessary. Note that the target node may be a dummy node (i.e., not       \
   * really in the tree).  After extracting the (real) node from the tree,     \
   * return it.  Return NULL if we can't find anything.                        \
   */                                                                          \
  static avl2_node_type *AVL_GUTS_NAME##_avl_delete(                           \
      avl_tree_type *tree, avl2_node_type **top, avl2_node_type *target,       \
      bool32_t *balancing_needed) {                                            \
    avl2_node_type *del_node;                                                  \
    int compare_result;                                                        \
                                                                               \
    /*                                                                         \
     * Did not find node in tree.                                              \
     */                                                                        \
    del_node = NULL;                                                           \
    if (!*top) {                                                               \
      *balancing_needed = FALSE;                                               \
      return (NULL);                                                           \
    }                                                                          \
                                                                               \
    compare_result = AVL_GUTS_COMPARE(tree, target, *top);                     \
    if (compare_result < 0) {                                                  \
      /*                                                                       \
       * Target is less than top, traverse the left link.                      \
       */                                                                      \
      del_node = AVL_GUTS_NAME##_avl_delete(tree, &(*top)->left, target,       \
                                            balancing_needed);                 \
      if (*balancing_needed) {                                                 \
        avl_balance_left_after_delete(top, balancing_needed);                  \
      }                                                                        \
    } else if (compare_result > 0) {                                           \
      /*                                                                       \
       * Target is more than top, traverse the right link.                     \
       */                                                                      \
      del_node = AVL_GUTS_NAME##_avl_delete(tree, &(*top)->right, target,      \
                                            balancing_needed);                 \
      if (*balancing_needed) {                                                 \
        avl_balance_right_after_delete(top, balancing_needed);                 \
      }                                                                        \
    } else {                                                                   \
      /*                                                                       \
       * Found entry in tree, delete it.                                       \
       */                                                                      \
      del_node = *top;                                                         \
                                                                               \
      if (!del_node->right) {                                                  \
        *top = del_node->left;                                                 \
        *balancing_needed = TRUE;                                              \
        del_node->left = NULL;                                                 \
        del_node->right = NULL;                                                \
        del_node->balance = BALANCED;                                          \
      } else if (!del_node->left) {                                            \
        *top = del_node->right;                                                \
        *balancing_needed = TRUE;                                              \
        del_node->left = NULL;                                                 \
        del_node->right = NULL;                                                \
        del_node->balance = BALANCED;                                          \
      } else {                                                                 \
        avl2_node_type *new_node;                                              \
                                                                               \
        new_node = avl_delete_replacement(&del_node->left, balancing_needed);  \
        new_node->left = del_node->left;                                       \
        new_node->right = del_node->right;                                     \
        new_node->balance = del_node->balance;                                 \
        *top = new_node;                                                       \
        del_node->left = NULL;                                                 \
        del_node->right = NULL;                                                \
        del_node->balance = BALANCED;                                          \
        if (*balancing_needed) {                                               \
          avl_balance_left_after_delete(top, balancing_needed);                \
        }                                                                      \
      }                                                                        \
    }                                                                          \
                                                                               \
    return (del_node);                                                         \
  }
