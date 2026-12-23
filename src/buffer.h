/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_BUFFER_H
#define FC_BUFFER_H
#include "types.h"

#include <stdbool.h>

extern PyTypeObject *Buffer_type;
bool register_Buffer(PyObject *module);

PyObject *Buffer_make_dense(World_t *world,
    void *data, Py_ssize_t size, Py_ssize_t count,
    bool readonly, const char *format);

PyObject *Buffer_make_shared(World_t *world,
    void *data, Py_ssize_t size, Py_ssize_t count,
    bool readonly, const char *format);

PyObject *Buffer_make_sparse(World_t *world,
    void **rows[], Py_ssize_t size, Py_ssize_t count,
    bool readonly, const char *format);

#endif//FC_BUFFER_H
