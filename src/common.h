/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_COMMON_H
#define FC_COMMON_H
#include "types.h"

int fc_lookup_path_iter(ecs_world_t *world, ecs_entity_t entity, PyObject *iter, ecs_entity_t *result);
const char * fc_as_utf8(PyObject *value);
int fc_unpack_n_uint32s(PyObject *tuple, size_t n, uint32_t **out);
#define fc_unpack_uint32s(TUPLE, ...) ((fc_unpack_n_uint32s)( \
    (TUPLE), \
    (sizeof((uint32_t *[]){ NULL, __VA_ARGS__ }) / sizeof(uint32_t *)) - 1, \
    (uint32_t *[]){ NULL, __VA_ARGS__ } + 1 \
))

#endif//FC_COMMON_H
