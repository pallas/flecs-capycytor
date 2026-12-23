/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_CONTEXT_H
#define FC_CONTEXT_H
#include "types.h"

#include <stdbool.h>

extern PyTypeObject *Context_type;
bool register_Context(PyObject *module);

PyObject *Context_make(PyObject *object, PyObject *args, PyCFunction enter, PyCFunction exit);

#endif//FC_CONTEXT_H
