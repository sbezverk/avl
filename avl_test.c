#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "avl_tree.h"

#define MAX_VERSION_IN_TREE 2

typedef struct stats_ {
  uint32_t c1;
  uint64_t c2;
} stats_t;

typedef struct stats_obj_ {
  uint64_t version;
  struct timespec ts;
  stats_t *stats;
} stats_obj_t;

void free_stats_obj_t(stats_obj_t *stat) {
  if (stat) {
    if (stat->stats) {
      free(stat->stats);
      stat->stats = NULL;
    }
    free(stat);
    stat = NULL;
  }
}

typedef struct version_node_ {
  avl2_node_type node;
  uint64_t version;
  stats_t *version_stat;
} version_node_t;

typedef struct afi_node_ {
  avl2_node_type node;
  uint16_t afi;
  uint32_t version_num;
  avl_tree_type *version_tree;
} afi_node_t;

typedef struct vrf_node_ {
  avl2_node_type node;
  char *node_string;
  uint32_t afi_num;
  avl_tree_type *afi_tree;
} vrf_node_t;

typedef struct stats_collector_ {
  uint32_t vrf_num;
  avl_tree_type *vrf_tree;
} stats_collector_t;

static stats_collector_t *collector = NULL;

avl_tree_type *init_avl2_tree(avl2_compare_type avl_compare) {
  avl_tree_type *tree = NULL;

  tree = calloc(1, sizeof(avl_tree_type));
  if (!tree) {
    // No memory
    return NULL;
  }
  if (avl2_init(tree, avl_compare, AVL_OPTION_DEFAULT) == NULL) {
    // failed to initialize
    return NULL;
  }

  return tree;
}

int insert_new_version_node(avl_tree_type *version_tree, uint64_t ver,
                            stats_t *stats) {
  version_node_t *version_entry = NULL;
  int rc = EXIT_SUCCESS;

  if (!version_tree || !stats) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    version_entry = calloc(1, sizeof(version_node_t));
    if (!version_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    version_entry->version_stat = calloc(1, sizeof(stats_t));
    if (!version_entry->version_stat) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    memcpy(version_entry->version_stat, stats, sizeof(stats_t));
    version_entry->version = ver;
    if (avl2_insert(version_tree, &version_entry->node) == NULL) {
      rc = EXIT_FAILURE;
    }
  }

  return rc;
}

int insert_new_afi_node(avl_tree_type *afi_tree, uint8_t afi, uint64_t ver,
                        stats_t *stats) {
  afi_node_t *afi_entry = NULL;
  int rc = EXIT_SUCCESS;

  if (!afi_tree || !stats) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    afi_entry = calloc(1, sizeof(afi_node_t));
    if (!afi_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    afi_entry->afi = afi;
    afi_entry->version_tree = init_avl2_tree(AVL_COMPARE_UINT64);
    if (!afi_entry->version_tree) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    rc = insert_new_version_node(afi_entry->version_tree, ver, stats);
  }
  if (rc == EXIT_SUCCESS) {
    afi_entry->version_num = 1;
    if (avl2_insert(afi_tree, &afi_entry->node) == NULL) {
      rc = EXIT_FAILURE;
    }
  }

  return rc;
}

int insert_new_vrf_node(avl_tree_type *vrf_tree, char *vrf_name, uint8_t afi,
                        uint64_t ver, stats_t *stats) {
  vrf_node_t *vrf_entry = NULL;
  int rc = EXIT_SUCCESS;

  if (!vrf_tree || !vrf_name || !stats) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    vrf_entry = calloc(1, sizeof(vrf_node_t));
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    vrf_entry->node_string = calloc(32, sizeof(char));
    memcpy(vrf_entry->node_string, vrf_name, 32);
    vrf_entry->afi_tree = init_avl2_tree(AVL_COMPARE_UINT16);
    if (!vrf_entry->afi_tree) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    rc = insert_new_afi_node(vrf_entry->afi_tree, afi, ver, stats);
  }
  if (rc == EXIT_SUCCESS) {
    vrf_entry->afi_num = 1;
    if (avl2_insert(vrf_tree, &vrf_entry->node) == NULL) {
      rc = EXIT_FAILURE;
    }
  }

  return rc;
}

stats_obj_t *get_version(const char *vrf_name, uint8_t afi, uint64_t ver) {
  int rc = EXIT_SUCCESS;
  stats_obj_t *stats = NULL;
  vrf_node_t *vrf_entry = NULL;
  vrf_node_t dummy_vrf;
  afi_node_t *afi_entry = NULL;
  afi_node_t dummy_afi;
  version_node_t *version_entry = NULL;
  version_node_t dummy_version;

  if (!collector || !collector->vrf_tree || !vrf_name) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    dummy_vrf.node_string = (char *)vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy_vrf.node);
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!vrf_entry->afi_tree) {
      // AFI tree is not initialized for this vrf name
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    dummy_afi.afi = afi;
    afi_entry = (afi_node_t *)avl2_search(vrf_entry->afi_tree, &dummy_afi.node);
    if (!afi_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!afi_entry->version_tree) {
      // Version tree is not initialized for this vrf/afi
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    dummy_version.version = ver;
    version_entry = (version_node_t *)avl2_search(afi_entry->version_tree,
                                                  &dummy_version.node);
    if (!version_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    version_entry = (version_node_t *)avl2_get_first(afi_entry->version_tree);
    if (version_entry) {
      stats = calloc(1, sizeof(stats_obj_t));
      if (stats) {
        rc = EXIT_FAILURE;
      } else {
        stats->version = version_entry->version;
        stats->stats = calloc(1, sizeof(stats_t));
        if (!stats->stats) {
          rc = EXIT_FAILURE;
        } else {
          memcpy(stats->stats, version_entry->version_stat, sizeof(stats_t));
        }
      }
    }
  }
  if (rc == EXIT_FAILURE && stats) {
    free(stats);
    stats = NULL;
  }

  return stats;
}

stats_obj_t **get_all_version(const char *vrf_name, uint8_t afi,
                              uint32_t *num) {
  int rc = EXIT_SUCCESS;
  uint32_t version_num = 0;
  stats_obj_t **stats = NULL;
  vrf_node_t *vrf_entry = NULL;
  vrf_node_t dummy_vrf;
  afi_node_t *afi_entry = NULL;
  afi_node_t dummy_afi;
  version_node_t *version_entry = NULL;
  uint32_t i = 0;

  if (!collector || !collector->vrf_tree || !vrf_name || !num) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    dummy_vrf.node_string = (char *)vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy_vrf.node);
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!vrf_entry->afi_tree) {
      // AFI tree is not initialized for this vrf name
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    dummy_afi.afi = afi;
    afi_entry = (afi_node_t *)avl2_search(vrf_entry->afi_tree, &dummy_afi.node);
    if (!afi_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!afi_entry->version_tree) {
      // Version tree is not initialized for this vrf/afi
      rc = EXIT_FAILURE;
    }
  }

  if (rc == EXIT_SUCCESS) {
    version_num = avl2_get_size(afi_entry->version_tree);
    if (version_num != afi_entry->version_num) {
      // Inconsistency found, dangerous to proceed
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    stats = calloc(version_num, sizeof(stats_obj_t *));
    if (!stats) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    version_entry = (version_node_t *)avl2_get_first(afi_entry->version_tree);
    if (version_entry) {
      stats[i] = calloc(1, sizeof(stats_obj_t));
      if (!stats[i]) {
        rc = EXIT_FAILURE;
      } else {
        stats[i]->version = version_entry->version;
        stats[i]->stats = calloc(1, sizeof(stats_t));
        if (!stats[i]->stats) {
          rc = EXIT_FAILURE;
        } else {
          memcpy(stats[i]->stats, version_entry->version_stat, sizeof(stats_t));
        }
      }
    }
  }
  if (rc == EXIT_SUCCESS) {
    for (i = 1; i < version_num && rc == EXIT_SUCCESS; i++) {
      version_entry = (version_node_t *)avl2_get_next(afi_entry->version_tree,
                                                      &version_entry->node);
      if (version_entry) {
        stats[i] = calloc(1, sizeof(stats_obj_t));
        if (!stats[i]) {
          rc = EXIT_FAILURE;
        } else {
          stats[i]->version = version_entry->version;
          stats[i]->stats = calloc(1, sizeof(stats_t));
          if (!stats[i]->stats) {
            rc = EXIT_FAILURE;
          } else {
            memcpy(stats[i]->stats, version_entry->version_stat,
                   sizeof(stats_t));
          }
        }
      }
    }
  }
  i = 0;
  if (rc == EXIT_FAILURE && stats) {
    for (uint32_t s = 0; s < version_num; s++) {
      free_stats_obj_t(stats[s]);
    }
    free(stats);
    stats = NULL;
  }
  if (rc == EXIT_SUCCESS) {
    *num = version_num;
  }

  return stats;
}

uint64_t *list_version(const char *vrf_name, uint8_t afi, uint32_t *num) {
  int rc = EXIT_SUCCESS;
  uint32_t version_num = 0;
  uint64_t *version = NULL;
  vrf_node_t *vrf_entry = NULL;
  vrf_node_t dummy_vrf;
  afi_node_t *afi_entry = NULL;
  afi_node_t dummy_afi;
  version_node_t *version_entry = NULL;
  uint32_t i = 0;

  if (!collector || !collector->vrf_tree || !vrf_name || !num) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    dummy_vrf.node_string = (char *)vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy_vrf.node);
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!vrf_entry->afi_tree) {
      // AFI tree is not initialized for this vrf name
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    dummy_afi.afi = afi;
    afi_entry = (afi_node_t *)avl2_search(vrf_entry->afi_tree, &dummy_afi.node);
    if (!afi_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!afi_entry->version_tree) {
      // Version tree is not initialized for this vrf/afi
      rc = EXIT_FAILURE;
    }
  }

  if (rc == EXIT_SUCCESS) {
    version_num = avl2_get_size(afi_entry->version_tree);
    if (version_num != afi_entry->version_num) {
      // Inconsistency found, dangerous to proceed
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    version = calloc(version_num, sizeof(uint64_t));
    if (!version) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    version_entry = (version_node_t *)avl2_get_first(afi_entry->version_tree);
    if (version_entry) {
      version[i] = version_entry->version;
    }
  }
  if (rc == EXIT_SUCCESS) {
    for (i = 1; i < version_num && rc == EXIT_SUCCESS; i++) {
      version_entry = (version_node_t *)avl2_get_next(afi_entry->version_tree,
                                                      &version_entry->node);
      if (!version_entry) {
        rc = EXIT_FAILURE;
        continue;
      }
      version[i] = version_entry->version;
    }
  }
  i = 0;
  if (rc == EXIT_FAILURE && afi) {
    free(version);
  }
  if (rc == EXIT_SUCCESS) {
    *num = version_num;
  }

  return version;
}

uint8_t *list_afi(const char *vrf_name, uint32_t *num) {
  int rc = EXIT_SUCCESS;
  uint32_t afi_num = 0;
  uint8_t *afi = NULL;
  vrf_node_t *vrf_entry = NULL;
  vrf_node_t dummy;
  afi_node_t *afi_entry = NULL;
  uint32_t i = 0;

  if (!collector || !collector->vrf_tree || !vrf_name || !num) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    dummy.node_string = (char *)vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy.node);
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!vrf_entry->afi_tree) {
      // AFI tree is not initialized for this vrf name
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    afi_num = avl2_get_size(vrf_entry->afi_tree);
    if (afi_num != vrf_entry->afi_num) {
      // Inconsistency found, dangerous to proceed
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    afi = calloc(afi_num, sizeof(uint8_t));
    if (!afi) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    afi_entry = (afi_node_t *)avl2_get_first(vrf_entry->afi_tree);
    if (afi_entry) {
      afi[i] = afi_entry->afi;
    }
  }
  if (rc == EXIT_SUCCESS) {
    for (i = 1; i < afi_num && rc == EXIT_SUCCESS; i++) {
      afi_entry =
          (afi_node_t *)avl2_get_next(vrf_entry->afi_tree, &afi_entry->node);
      if (!afi_entry) {
        rc = EXIT_FAILURE;
        continue;
      }
      afi[i] = afi_entry->afi;
    }
  }
  i = 0;
  if (rc == EXIT_FAILURE && afi) {
    free(afi);
  }
  if (rc == EXIT_SUCCESS) {
    *num = afi_num;
  }

  return afi;
}

char **list_vrfs(uint32_t *num) {
  int rc = EXIT_SUCCESS;
  uint32_t vrf_num = 0;
  char **vrfs = NULL;
  vrf_node_t *vrf_entry = NULL;
  uint32_t i = 0;

  if (!collector || !collector->vrf_tree || !num) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    vrf_num = avl2_get_size(collector->vrf_tree);
    if (vrf_num != collector->vrf_num) {
      // Inconsistency found, dangerous to proceed
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    vrfs = calloc(vrf_num, sizeof(char *));
    if (!vrfs) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    vrf_entry = (vrf_node_t *)avl2_get_first(collector->vrf_tree);
    if (vrf_entry) {
      vrfs[i] = calloc(strlen(vrf_entry->node_string) + 1, sizeof(char));
      if (!vrfs[i]) {
        rc = EXIT_FAILURE;
      } else {
        memcpy(vrfs[i], vrf_entry->node_string, strlen(vrf_entry->node_string));
      }
    }
  }
  if (rc == EXIT_SUCCESS) {
    for (i = 1; i < vrf_num && rc == EXIT_SUCCESS; i++) {
      vrf_entry =
          (vrf_node_t *)avl2_get_next(collector->vrf_tree, &vrf_entry->node);
      if (!vrf_entry) {
        rc = EXIT_FAILURE;
        continue;
      }
      vrfs[i] = calloc(strlen(vrf_entry->node_string) + 1, sizeof(char));
      if (!vrfs[i]) {
        rc = EXIT_FAILURE;
      } else {
        memcpy(vrfs[i], vrf_entry->node_string, strlen(vrf_entry->node_string));
      }
    }
  }
  i = 0;
  if (rc == EXIT_FAILURE && vrfs) {
    while (vrfs[i] && i < vrf_num) {
      free(vrfs[i]);
      vrfs[i] = NULL;
      i++;
    }
    free(vrfs);
  }
  if (rc == EXIT_SUCCESS) {
    *num = vrf_num;
  }

  return vrfs;
}

int add_stats(char *vrf, uint8_t afi, uint64_t ver, stats_t *stats) {
  int rc = EXIT_SUCCESS;
  if (!collector || !vrf || !stats) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    // Reminder: Track VRF removal to free up resources
    if (!collector->vrf_tree) {
      collector->vrf_tree = init_avl2_tree(AVL_COMPARE_STRING);
      if (!collector->vrf_tree) {
        rc = EXIT_FAILURE;
      }
    }
  }
  if (rc == EXIT_SUCCESS) {
    // Check if vrf is already exist
    vrf_node_t dummy_node;
    vrf_node_t *vrf_entry = NULL;
    dummy_node.node_string = vrf;
    vrf_entry =
        (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy_node.node);
    if (!vrf_entry) {
      // New VRF entry, need to instantiate it
      rc = insert_new_vrf_node(collector->vrf_tree, vrf, afi, ver, stats);
      if (rc == EXIT_SUCCESS) {
        collector->vrf_num++;
      }
    } else {
      // VRF already exists, check AFI tree
      if (!vrf_entry->afi_tree) {
        // AFI tree is not initialized, initializing it and add stats
        vrf_entry->afi_tree = init_avl2_tree(AVL_COMPARE_INT16);
        if (!vrf_entry->afi_tree) {
          rc = EXIT_FAILURE;
        } else {
          rc = insert_new_afi_node(vrf_entry->afi_tree, afi, ver, stats);
          if (rc == EXIT_SUCCESS) {
            vrf_entry->afi_num++;
          }
        }
      } else {
        // AFI tree already exists, check for AFI value
        afi_node_t dummy_afi;
        afi_node_t *afi_entry = NULL;
        dummy_afi.afi = afi;
        afi_entry =
            (afi_node_t *)avl2_search(vrf_entry->afi_tree, &dummy_afi.node);
        if (!afi_entry) {
          rc = insert_new_afi_node(vrf_entry->afi_tree, afi, ver, stats);
          if (rc == EXIT_SUCCESS) {
            vrf_entry->afi_num++;
          }
        } else {
          // AFI value already in the tree, check if version tree is initialized
          if (!afi_entry->version_tree) {
            // Version tree is not initialized, initializing it and add stats
            afi_entry->version_tree = init_avl2_tree(AVL_COMPARE_UINT64);
            if (!afi_entry->version_tree) {
              rc = EXIT_FAILURE;
            } else {
              rc = insert_new_version_node(afi_entry->version_tree, ver, stats);
              if (rc == EXIT_SUCCESS) {
                afi_entry->version_num++;
              }
            }
          } else {
            // Version tree was initialized, need to check number of versions
            // and version value
            version_node_t dummy_version;
            version_node_t *version_entry = NULL;
            dummy_version.version = ver;
            version_entry = (version_node_t *)avl2_search(
                afi_entry->version_tree, &dummy_version.node);
            if (!version_entry) {
              if (afi_entry->version_num + 1 > MAX_VERSION_IN_TREE) {
                // Cannot add, will exceed number of allowed entries, need to
                // remove the oldest first
                version_entry =
                    (version_node_t *)avl2_get_first(afi_entry->version_tree);
                if (!version_entry) {
                  rc = EXIT_FAILURE;
                } else {
                  if (avl2_delete(afi_entry->version_tree,
                                  &version_entry->node) == NULL) {
                    rc = EXIT_FAILURE;
                  } else {
                    // On successful removal of a version from the tree,
                    // decrementing count
                    afi_entry->version_num--;
                  }
                }
              }
              rc = insert_new_version_node(afi_entry->version_tree, ver, stats);
              if (rc == EXIT_SUCCESS) {
                afi_entry->version_num++;
              }
            } else {
              // Version already in the tree, dp nothing
            }
          }
        }
      }
    }
  }

  return rc;
}

void cleanup_version_tree(avl2_node_type *node, avl_tree_type *tree) {
  version_node_t *version_node = (version_node_t *)node;
  free(version_node->version_stat);
  version_node->version_stat = NULL;
  free(version_node);
  version_node = NULL;
}

void cleanup_afi_tree(avl2_node_type *node, avl_tree_type *tree) {
  afi_node_t *afi_node = (afi_node_t *)node;
  if (afi_node->version_tree) {
    avl2_destroy(afi_node->version_tree, cleanup_version_tree);
  }
  free(afi_node->version_tree);
  afi_node->version_tree = NULL;
  free(afi_node);
  afi_node = NULL;
}

void cleanup_vrf_tree(avl2_node_type *node, avl_tree_type *tree) {
  vrf_node_t *vrf_node = (vrf_node_t *)node;
  if (vrf_node->afi_tree) {
    avl2_destroy(vrf_node->afi_tree, cleanup_afi_tree);
  }
  free(vrf_node->node_string);
  vrf_node->node_string = NULL;
  free(vrf_node->afi_tree);
  vrf_node->afi_tree = NULL;
  free(vrf_node);
  vrf_node = NULL;
}

int remove_vrf_afi(char *vrf_name, uint8_t afi) {
  int rc = EXIT_SUCCESS;
  vrf_node_t *vrf_entry = NULL;
  afi_node_t *afi_entry = NULL;

  if (!collector || !collector->vrf_tree || !vrf_name) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    vrf_node_t dummy;
    dummy.node_string = vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy.node);
    if (!vrf_entry) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    if (!vrf_entry->afi_tree) {
      rc = EXIT_FAILURE;
    }
  }
  if (rc == EXIT_SUCCESS) {
    afi_node_t dummy_afi;
    dummy_afi.afi = afi;
    afi_entry = (afi_node_t *)avl2_search(vrf_entry->afi_tree, &dummy_afi.node);
    if (afi_entry) {
      if (afi_entry->version_tree) {
        avl2_destroy(afi_entry->version_tree, cleanup_version_tree);
        free(afi_entry->version_tree);
      }
      if (avl2_delete(vrf_entry->afi_tree, &afi_entry->node)) {
        vrf_entry->afi_num--;
        free(afi_entry);
        afi_entry = NULL;
      }
    }
  }

  return rc;
}

int remove_vrf(char *vrf_name) {
  int rc = EXIT_SUCCESS;
  if (!collector || !collector->vrf_tree || !vrf_name ||
      collector->vrf_num == 0) {
    rc = EXIT_FAILURE;
  }
  if (rc == EXIT_SUCCESS) {
    vrf_node_t dummy;
    vrf_node_t *vrf_entry = NULL;
    dummy.node_string = vrf_name;
    vrf_entry = (vrf_node_t *)avl2_search(collector->vrf_tree, &dummy.node);
    if (vrf_entry) {
      if (vrf_entry->afi_tree) {
        avl2_destroy(vrf_entry->afi_tree, cleanup_afi_tree);
        free(vrf_entry->afi_tree);
      }
      if (avl2_delete(collector->vrf_tree, &vrf_entry->node)) {
        collector->vrf_num--;
        free(vrf_entry->node_string);
        vrf_entry->node_string = NULL;
        free(vrf_entry);
        vrf_entry = NULL;
      }
    }
  }

  return rc;
}

void destroy_collector() {
  if (!collector) {
    return;
  }
  if (collector->vrf_tree) {
    avl2_destroy(collector->vrf_tree, cleanup_vrf_tree);
  }
  free(collector->vrf_tree);
  collector->vrf_tree = NULL;

  free(collector);
}

int main() {

  int rc = EXIT_SUCCESS;

  collector = calloc(1, sizeof(stats_collector_t));
  if (!collector) {
    fprintf(stderr, "failed to allocate memory for stats collector\n");
    return EXIT_FAILURE;
  }
  stats_t s1 = {.c1 = 100, .c2 = 200};

  rc = add_stats("vrf_a", 0, 200, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = add_stats("vrf_a", 5, 100, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = add_stats("vrf_b", 0, 200, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = add_stats("vrf_b", 0, 201, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = add_stats("vrf_c", 0, 300, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }
  rc = add_stats("vrf_c", 5, 300, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }
  rc = add_stats("vrf_c", 5, 301, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = remove_vrf("vrf_c");
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to remove vrf1\n");
    return rc;
  }

  rc = add_stats("vrf_d", 5, 300, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  rc = add_stats("vrf_d", 0, 300, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }
  rc = remove_vrf_afi("vrf_d", 0);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to remove vrf afi\n");
    return rc;
  }

  rc = add_stats("vrf_d", 10, 300, &s1);
  if (rc == EXIT_FAILURE) {
    fprintf(stderr, "failed to add stat s1\n");
    return rc;
  }

  char **vrfs = NULL;
  uint8_t *afi = NULL;
  uint64_t *version = NULL;
  uint32_t vrf_num = 0;
  uint32_t afi_num = 0;
  uint32_t version_num = 0;
  stats_obj_t **stats = NULL;

  vrfs = list_vrfs(&vrf_num);
  printf("number of vrfs: %d\n", vrf_num);
  for (uint32_t i = 0; i < vrf_num; i++) {
    printf("vrf name: %s\n", vrfs[i]);
    afi = list_afi(vrfs[i], &afi_num);
    printf("\tnumber of afi: %d\n", afi_num);
    for (uint32_t a = 0; a < afi_num; a++) {
      printf("\t\tafi: %d\n", afi[a]);
      version = list_version(vrfs[i], afi[a], &version_num);
      printf("\t\t\tnumber of versions: %d\n", version_num);
      for (uint32_t v = 0; v < version_num; v++) {
        printf("\t\t\t\tversion: %lu\n", version[v]);
      }
      free(version);
      version = NULL;
      stats = get_all_version(vrfs[i], afi[a], &version_num);
      printf("\t\t\tnumber of stats: %d\n", version_num);
      for (uint32_t s = 0; s < version_num; s++) {
        printf("\t\t\t\tStats struct -- version: %lu c1: %u c2: %lu\n",
               stats[s]->version, stats[s]->stats->c1, stats[s]->stats->c2);
        free_stats_obj_t(stats[s]);
      }
      free(stats);
      stats = NULL;
    }
    free(afi);
    afi = NULL;
    free(vrfs[i]);
    vrfs[i] = NULL;
  }
  free(vrfs);
  vrfs = NULL;

  destroy_collector();

  return EXIT_SUCCESS;
}