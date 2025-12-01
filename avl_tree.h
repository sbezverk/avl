#pragma once
/*
 * avl_tree.h -- AVL tree prototypes
 */

/*
 * Set up the default EDT values for this file.
 *
 * Default_Publication: API_reference
 *     Default_Chapter: Fast AVL(avl2)
 *    Default_Category: function
 *    Default_Audience: toolkit
 *    Default_Codefile: /lib/ios/src/avl_tree.c
 *      Default_Header: lib/ios/avl_tree.h
 */

/*
 * AVL tree wrapper
 */
/*
 * This implementation of AVL has been specifically designed towards
 * better performance when compared to the other implementations in
 * libios and lib/avl. For key types like 32 and 64 bit signed and
 * unsigned integers, strings and MIB lexicographic strings, this
 * implementation provides accelerated operations. For the user defined
 * types it provides slower operations in the form of comparison call
 * backs.
 */
#include <stdint.h>
#include <stdlib.h>

/*
 * edt: * struct avl2_node_type
 * Defines the left and right sub trees along with the current
 * balance status.
 *
 * Element: left
 *    Left child
 * Element: right
 *    Right child
 * Element: balance
 *    Balance factor
 * Elemant: data
 *    Start of user data
 */
/*ISSU_DATASET_IGNORE_BLOCK_BEGIN*/
typedef struct avl2_node_type_ {
  struct avl2_node_type_ *left;  /* Left child */
  struct avl2_node_type_ *right; /* Right child */
  int balance;                   /* Current balance status */
  unsigned char data[0] __attribute__((aligned(sizeof(void *))));
} avl2_node_type __attribute__((aligned(sizeof(void *))));
/*ISSU_DATASET_IGNORE_BLOCK_END*/

typedef int bool32_t;

#define FALSE 0
#define TRUE 1
/*
 * A walker node is called at each node in the tree.  It returns FALSE to
 * stop the walk.
 */
typedef bool32_t (*avl2_walker_type)(avl2_node_type *node, void *paramptr);

/*
 * edt: * typedef avl2_compare_type
 *
 * A comparison routine is defined by the called to return comparisons
 * about two elements in the tree. Negative number implies that node1 <
 * node2, 0 implies that node1 == node2, positive numbers imply that
 * node1 > node2.
 *
 * The following comparison functions are defined by the library and using one
 * of these is recommended where possible to improve performance. To use these
 * functions the element being compared must be immediately after the
 * avl2_node_type element in your data structure.
 *
 * AVL_COMPARE_INT32  - 32 bit signed integers
 * AVL_COMPARE_STRING - strings in the form of a char *
 * AVL_COMPARE_INT64  - 64 bit signed integers
 * AVL_COMPARE_UINT32 - 32 bit unsigned integers
 * AVL_COMPARE_UINT64 - 64 bit unsigned integers
 * AVL_COMPARE_MIBSTR - strings in the form of a char * using miblex order
 * AVL_COMPARE_UINT16 - 16 bit unsigned integers
 * AVL_COMPARE_INLINE_STRING - strings in the form of a char[array]
 */

typedef int (*avl2_compare_type)(avl2_node_type *node1, avl2_node_type *node2);

#define AVL_COMPARE_INT32 ((avl2_compare_type)1)
#define AVL_COMPARE_STRING ((avl2_compare_type)2)
#define AVL_COMPARE_INT64 ((avl2_compare_type)3)
#define AVL_COMPARE_UINT32 ((avl2_compare_type)4)
#define AVL_COMPARE_UINT64 ((avl2_compare_type)5)
#define AVL_COMPARE_MIBSTR ((avl2_compare_type)6)
#define AVL_COMPARE_UINT16 ((avl2_compare_type)7)
#define AVL_COMPARE_INT16 ((avl2_compare_type)8)
#define AVL_COMPARE_INLINE_STRING ((avl2_compare_type)9)

/* Add new types here and increment AVL_COMPARE_MAX  */
#define AVL_COMPARE_MAX ((avl2_compare_type)10)
/* Needs to have the max value */

/*
 * edt: * enum avl_option_type
 * Reserved option for future
 */
typedef enum {
  AVL_OPTION_DEFAULT,
} avl_option_type;

/*
 * edt: * struct avl_tree_type
 * AVL tree data structure
 *
 * Element: root
 *    Pointer to root node of the tree
 * Element: avl_key
 *    Key type used by the tree
 * Element: avl_compare
 *    Pointer to function for node comparison
 */
/*ISSU_DATASET_INGORE_BLOCK_BEGIN*/
typedef struct avl_tree_type_ {
  avl2_node_type *root; /* root of the tree */
  unsigned int avl_key; /* starts at data[0] in node */
  avl2_compare_type avl_compare;
} avl_tree_type;
/*ISSU_DATASET_IGNORE_BLOCK_END*/

typedef void (*avl_del_type)(avl2_node_type *node, avl_tree_type *tree);

/*
 * Exports
 */

/* edt: * * avl2_init()
 * Initializes the AVL tree.
 *
 *   Return: avl_tree_type
 *           NULL -- The AVL tree has not been initialized.
 *
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 * Argument: avl2_compare_type avl_compare.
 * Argument: avl_option_type avl_option.
 *      Use:
 *           To initialize the AVL tree.
 */
avl_tree_type *avl2_init(avl_tree_type *tree, avl2_compare_type avl_compare,
                         avl_option_type avl_option);

/* edt: * * avl2_destroy()
 * Destroys the AVL tree.
 *
 *   Return: void
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 * Argument: avl_del_type user_del_fptr - Function Pointer providing the
 *           the call back delete function provided by the user. If the
 *           function is supplied it'll be called for each node in the tree
 *           and the function provided is responsible for doing any cleanup
 *           including freeing the node if necessary. If the function is not
 *           provided the library will free each node in the tree and no other
 *           cleanup will be done.
 *      Use:
 *           Destroys the entire tree.
 */
void avl2_destroy(avl_tree_type *tree, avl_del_type user_del_fptr);

/* edt: * * avl2_show()
 * Shows the AVL tree.
 *
 *   Return: void.
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           Shows the AVL tree.
 */
void avl2_show(avl_tree_type *tree);

/* edt: * * avl2_get_size()
 * Returns the size of an AVL tree.
 *
 *   Return: unsigned int
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           Returns the size of an AVL tree.
 *           O(n) complexity -- recursive depth-first walk
 */
unsigned int avl2_get_size(avl_tree_type *tree);

/* edt: * * avl2_get_first()
 * Returns the first node of an AVL tree.
 *
 *   Return: avl2_node_type *
 *           pointer -- A pointer to the first node in the AVL tree.
 *
 *           NULL -- The AVL tree does not exist.
 *
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           The first node in the AVL tree is the node with the lowest
 *           key value.
 *
 *           The avl2_get_first() function is the low-level function for walking
 *           an AVL tree.
 *  Related: avl2_get_next()
 */
avl2_node_type *avl2_get_first(avl_tree_type *tree);

/* edt: * * avl2_is_empty()
 * Returns TRUE if the AVL tree is empty.
 *
 * Return: bool32_t
 *
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           Returns TRUE if the avl tree has zero size.
 */
static inline bool32_t avl2_is_empty(avl_tree_type *tree) {
  return (!tree || !tree->root);
}

/* edt: * * avl2_get_last()
 * Returns the last node of an AVL tree.
 *
 *   Return: avl2_node_type *
 *           pointer -- A pointer to the last node in the AVL tree.
 *
 *           NULL -- The AVL tree does not exist.
 *
 * Argument: avl_tree_type *tree IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           The last node in the AVL tree is the node with the highest
 *           key value.
 *
 *           The avl2_get_last() function is the low-level function for walking
 *           an AVL tree.
 *  Related: avl2_get_next()
 */
avl2_node_type *avl2_get_last(avl_tree_type *tree);

/* edt: * * avl2_get_prev()
 * Returns the previous node in the tree in key sequence that is less
 * than a specified value.
 *
 *   Return: avl2_node_type *
 *            pointer -- Pointer to the previous node in the AVL tree.
 *
 *            NULL -- A previous node does not exist.
 *
 * Argument: avl_tree_type *tree
 * Argument: avl2_node_type *node IN
 *           avl_tree_type.
 *      Use:
 *           The avl2_get_prev() function is a low-level function for
 *           searching an AVL tree.
 *  Related: avl2_get_next()
 */
avl2_node_type *avl2_get_prev(avl_tree_type *tree, avl2_node_type *node);

/* edt: * * avl2_get_next()
 * Returns the next node in the tree in key sequence that is greater
 * than a specified value.
 *
 *   Return: avl2_node_type *
 *           pointer -- Pointer to the next node in the AVL tree.
 *
 *           NULL -- The AVL tree does not exist.
 *
 * Argument: avl_tree_type *tree
 * Argument: avl2_node_type *node IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           The avl2_get_next() function is the low-level function for
 *           searching an AVL tree.
 *  Related: avl2_get_first(), avl2_get_prev()
 */
avl2_node_type *avl2_get_next(avl_tree_type *tree, avl2_node_type *node);

/* edt: * * avl2_get_greater_equal()
 * Returns the next node in the tree in key sequence that is greater
 * than or equal to a specified value.
 *
 *   Return: avl2_node_type *
 *            pointer -- Pointer to the next node in the AVL tree.
 *
 *            NULL -- The AVL tree does not exist.
 *
 * Argument: avl_tree_type *tree
 * Argument: avl2_node_type *node IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           The avl2_get_greater_equal() function is the low-level function for
 *           searching an AVL tree.
 *  Related: avl2_get_first(), avl2_get_prev()
 */
avl2_node_type *avl2_get_greater_equal(avl_tree_type *tree,
                                       avl2_node_type *node);

/* edt: * * avl2_search()
 * Searches the tree using the specified comparison function and
 * returns any matching node.
 *
 *   Return: avl2_node_type *
 *           pointer -- Pointer to the matching node.
 *
 *           NULL -- No matching node was found.
 * Argument: avl_tree_type *tree
 * Argument: avl2_node_type *node IN
 *           Tree, or root, node of the tree.
 *      Use:
 *           The avl2_search() function is the low-level function for searching
 */
avl2_node_type *avl2_search(avl_tree_type *tree, avl2_node_type *node);

/* edt: * * avl2_insert()
 * Inserts into the AVL tree a previously initialized node that is not
 * currently in the tree.
 *
 *   Return: avl2_node_type *
 *           pointer -- Pointer to the node inserted into the AVL tree.
 *
 *           NULL -- The node was not inserted.
 * Argument: avl_tree_type *tree IN
 *           Pointer to a pointer to the tree, or root, node of the tree.
 *           If the pointer to the top node is NULL, 'new' becomes the
 *           root node of the tree.
 * Argument: avl2_node_type *node IN
 *           Pointer to the new, initialized node to be inserted into
 *           the tree.
 *      Use:
 *           The avl2_insert() function is the low-level function for inserting
 *  Related: avl2_delete()
 */
avl2_node_type *avl2_insert(avl_tree_type *tree, avl2_node_type *node);

/* edt: * * avl2_delete()
 * Deletes a node of an AVL tree.
 *
 *   Return: avl2_node_type *
 *           pointer -- A pointer to the node to be deleted from the AVL tree.
 *
 *           NULL -- The AVL tree does not exist.
 *
 * Argument: avl_tree_type *tree IN
 *           Pointer to a pointer to the tree, or root, node of a tree.
 * Argument: avl2_node_type *node IN
 *           Pointer to the node to be deleted.
 *      Use:
 *           You must provide the storage for balancing_needed. However,
 *           you do not need to worry about performing the balancing of
 *           the tree. This is performed by the avl2_delete() function.
 *  Related: avl2_insert()
 */
avl2_node_type *avl2_delete(avl_tree_type *tree, avl2_node_type *node);

/* edt: * * avl2_walk()
 * Traverses (walks) the AVL tree, calling the specified function
 * at each node.
 *
 *   Return: bool32_t
 *           TRUE -- A NULL element was specified, or the walk
 *           terminated normally.
 *
 *           FALSE -- The walk was aborted, or the contents of the tree
 *           changed during the walk.
 * Argument: avl_tree_type *tree IN
 *           Tree to be tested for linkage on the free list.
 * Argument: avl2_walker_type proc IN
 *           Function to be called for each node in the tree.
 * Argument: void *paramptr
 *           Client context for 'proc' walk callback.
 *      Use:
 *           The walk is done in key order across the tree. You can
 *           think of avl2_walk() as the functional equivalent of a LISP
 *           apply function.
 *
 *           The avl2_walk() function is the low-level function for
 *           walking an AVL tree.
 *  Related: avl2_get_first(), avl2_get_next()
 */
bool32_t avl2_walk(avl_tree_type *tree, avl2_walker_type proc, void *paramptr);

/* edt: * * avl2_walk_next()
 * Traverses (walks) the AVL tree, greater than a specific value, calling
 * the specified function at each node.
 *
 *   Return: bool32_t
 *           TRUE -- A NULL element was specified, or the walk
 *           terminated normally.
 *
 *           FALSE -- The walk was aborted, or the contents of the tree
 *           changed during the walk.
 * Argument: avl_tree_type *tree IN
 *           Tree to be tested for linkage on the free list.
 * Argument: avl2_node_type *node IN
 *           Place where to start.
 * Argument: avl2_walker_type proc IN
 *           Function to be called for each node in the tree.
 * Argument: void *paramptr
 *           Client context for 'proc' walk callback.
 *      Use:
 *           The walk is done in key order across the tree, but starts
 *           at a specific value. Can be used for incremental walks for
 *           chunked DB reads. One example is when reading only 100 items
 *           at a time from an EDM server and resuming from each previous
 *           index in the DB.
 *
 *           The avl2_walk() function is the low-level function for
 *           walking an AVL tree.
 *  Related: avl2_walk(), avl2_walk_greater_equal(), avl2_get_next()
 */
bool32_t avl2_walk_next(avl_tree_type *tree, avl2_node_type *node,
                        avl2_walker_type proc, void *paramptr);

/* edt: * * avl2_walk_greater_equal()
 * Traverses (walks) the AVL tree, greater than or equal a specific value,
 * calling the specified function at each node.
 *
 *   Return: bool32_t
 *           TRUE -- A NULL element was specified, or the walk
 *           terminated normally.
 *
 *           FALSE -- The walk was aborted, or the contents of the tree
 *           changed during the walk.
 * Argument: avl_tree_type *tree IN
 *           Tree to be tested for linkage on the free list.
 * Argument: avl2_node_type *node IN
 *           Place where to start.
 * Argument: avl2_walker_type proc IN
 *           Function to be called for each node in the tree.
 * Argument: void *paramptr
 *           Client context for 'proc' walk callback.
 *      Use:
 *           The walk is done in key order across the tree, but starts
 *           at a specific value. Can be used for incremental walks for
 *           chunked DB reads. One example is when reading only 100 items
 *           at a time from an EDM server and resuming from each previous
 *           index in the DB.
 *
 *           The avl2_walk() function is the low-level function for
 *           walking an AVL tree.
 *  Related: avl2_walk(), avl2_walk_next(), avl2_get_next()
 */
bool32_t avl2_walk_greater_equal(avl_tree_type *tree, avl2_node_type *node,
                                 avl2_walker_type proc, void *paramptr);
