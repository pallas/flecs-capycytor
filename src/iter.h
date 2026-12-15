/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_ITER_H
#define FC_ITER_H
#include "types.h"

extern PyTypeObject *Iter_type;
bool register_Iter(PyObject *module);

ecs_iter_t *to_Iter(World_t *world, Iter_t *self);
#define to_Iter(WORLD, SELF) ((SELF) ? (to_Iter)((WORLD), (SELF)) : 0)

Iter_t *Iter_make(World_t *world, PyObject *owner, ecs_iter_t iter);

#endif//FC_ITER_H
