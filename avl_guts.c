/*
 * avl_guts.c -- AVL tree helper
 */

/*
 * Generic AVL tree support
 */

#include "avl_guts.h"
#include <stdint.h>
#include <string.h>

/*
 * In order to implement a new type add the compare function to the list
 * below and also append the new type to the vector at the end of the
 * file. Make sure the same ordering is listed in avl_tree.h.
 * When adding functions, ensure the value returned will fit in an 'int'
 * type.  Note: subtracting two 32-bit numbers does not result in a value
 * that fits in an 'int', hence the functions defined below do two
 * comparisons.  The compiler optimises this to a single comparison in the
 * assembler.
 */

/*
 * User defined
 */
static inline int user_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                   avl2_node_type *node2) {
  return (tree->avl_compare(node1, node2));
}
AVL_GUTS(USER, user_avl_compare)

/*
 * Signed 32-bit integer
 */
static inline int int32_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                    avl2_node_type *node2) {
  if (*(int32_t *)node1->data < *(int32_t *)node2->data) {
    return (-1);
  } else if (*(int32_t *)node1->data > *(int32_t *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(INT32, int32_avl_compare)

/*
 * Unsigned 32-bit integer
 */
static inline int uint32_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                     avl2_node_type *node2) {
  if (*(uint32_t *)node1->data < *(uint32_t *)node2->data) {
    return (-1);
  } else if (*(uint32_t *)node1->data > *(uint32_t *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(UINT32, uint32_avl_compare)

/*
 * Signed 64-bit integer
 */
static inline int int64_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                    avl2_node_type *node2) {
  if (*(int64_t *)node1->data < *(int64_t *)node2->data) {
    return (-1);
  } else if (*(int64_t *)node1->data > *(int64_t *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(INT64, int64_avl_compare)

/*
 * Unsigned 64-bit integer
 */
static inline int uint64_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                     avl2_node_type *node2) {
  if (*(uint64_t *)node1->data < *(uint64_t *)node2->data) {
    return (-1);
  } else if (*(uint64_t *)node1->data > *(uint64_t *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(UINT64, uint64_avl_compare)

/*
 * String, alphanumeric ordering
 */
static inline int string_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                     avl2_node_type *node2) {
  return (strcmp(*(char **)node1->data, *(char **)node2->data));
}
AVL_GUTS(STRING, string_avl_compare)

/*
 * String, MIB-lexicographic ordering
 */
static inline int mibstr_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                     avl2_node_type *node2) {
  int len1 = truncate_long_to_int(strlen(*(char **)node1->data));
  int len2 = truncate_long_to_int(strlen(*(char **)node2->data));

  if (len1 < len2) {
    return (-1);
  } else if (len1 > len2) {
    return (1);
  } else {
    return (strcmp(*(char **)node1->data, *(char **)node2->data));
  }
}
AVL_GUTS(MIBSTR, mibstr_avl_compare)

/*
 * Signed 16-bit integer
 */
static inline int int16_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                    avl2_node_type *node2) {
  if (*(short *)node1->data < *(short *)node2->data) {
    return (-1);
  } else if (*(short *)node1->data > *(short *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(INT16, int16_avl_compare)

/*
 * Unsigned 16-bit integer
 */
static inline int uint16_avl_compare(avl_tree_type *tree, avl2_node_type *node1,
                                     avl2_node_type *node2) {
  if (*(unsigned short *)node1->data < *(unsigned short *)node2->data) {
    return (-1);
  } else if (*(unsigned short *)node1->data > *(unsigned short *)node2->data) {
    return (1);
  } else {
    return (0);
  }
}
AVL_GUTS(UINT16, uint16_avl_compare)

#define INLINE_STRING_AVL_COMPARE(tree, node1, node2)                          \
  (strcmp((char *)((node1)->data), (char *)((node2)->data)))
AVL_GUTS(INLINE_STRING, INLINE_STRING_AVL_COMPARE)

#define AVL_GUTS_VECTOR(AVL_GUTS_NAME)                                         \
  {                                                                            \
    AVL_GUTS_NAME##_avl_get_prev, AVL_GUTS_NAME##_avl_get_next,                \
        AVL_GUTS_NAME##_avl_search, AVL_GUTS_NAME##_avl_insert,                \
        AVL_GUTS_NAME##_avl_delete, AVL_GUTS_NAME##_avl_walk_next,             \
  }

avl_vector_type avl_vector[] = {
    AVL_GUTS_VECTOR(USER),          /* User compare func  */
    AVL_GUTS_VECTOR(INT32),         /* AVL_COMPARE_INT32  */
    AVL_GUTS_VECTOR(STRING),        /* AVL_COMPARE_STRING */
    AVL_GUTS_VECTOR(INT64),         /* AVL_COMPARE_INT64  */
    AVL_GUTS_VECTOR(UINT32),        /* AVL_COMPARE_UINT32 */
    AVL_GUTS_VECTOR(UINT64),        /* AVL_COMPARE_UINT64 */
    AVL_GUTS_VECTOR(MIBSTR),        /* AVL_COMPARE_MIBSTR */
    AVL_GUTS_VECTOR(UINT16),        /* AVL_COMPARE_UINT16 */
    AVL_GUTS_VECTOR(INT16),         /* AVL_COMPARE_INT16  */
    AVL_GUTS_VECTOR(INLINE_STRING), /* AVL_COMPARE_INLINE_STRING */
};