/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_COMMON_H
#define FC_COMMON_H
#include "types.h"

#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <pythoncapi_compat.h>

#include <flecs.h>

int fc_lookup_path_iter(ecs_world_t *world, ecs_entity_t entity, PyObject *iter, ecs_entity_t *result);
const char * fc_as_utf8(PyObject *value);
int fc_unpack_n_uint32s(PyObject *tuple, size_t n, uint32_t *out[]);
#define fc_unpack_uint32s(TUPLE, ...) ((fc_unpack_n_uint32s)( \
    (TUPLE), \
    (sizeof((uint32_t *[]){ NULL, __VA_ARGS__ }) / sizeof(uint32_t *)) - 1, \
    (uint32_t *[]){ NULL, __VA_ARGS__ } + 1 \
))

int fc_unpack_n_types(PyObject *tuple, size_t n_types, PyTypeObject *types[], size_t n, PyObject **out[]);
#define fc_unpack_types(TUPLE, N_TYPES, TYPES, ...) ((fc_unpack_n_types)( \
    (TUPLE), \
    (N_TYPES), \
    (TYPES), \
    (sizeof((PyObject **[]){ NULL, __VA_ARGS__ }) / sizeof(PyObject **)) - 1, \
    (PyObject **[]){ NULL, __VA_ARGS__ } + 1 \
))

PyObject *fc_key_error(PyObject *key);

#endif//FC_COMMON_H
