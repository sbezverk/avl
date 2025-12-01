package(default_visibility = ["//visibility:public"])

cc_library(
    name = "avl",
    srcs = [
        "avl_guts.c",
        "avl_guts.h",
        "avl_private.h",
        "avl_tree.c",
        "avl_tree.h",
    ],
    hdrs = ["avl_tree.h"],
    copts = [
        "--std=c23",
        "-g",
        "-O0",
    ],
    deps = [
    ],
)

cc_binary(
    name = "avl_test",
    srcs = [
        "avl_test.c",
    ],
    copts = [
        "--std=c23",
        "-g",
        "-O0",
    ],
    deps = [
        "avl",
    ],
)
