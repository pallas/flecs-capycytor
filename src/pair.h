/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_PAIR_H
#define FC_PAIR_H
#include "types.h"

extern PyTypeObject *Pair_type;
bool register_Pair(PyObject *module);

ecs_id_t to_Pair(World_t *world, Pair_t *self);
Pair_t *Pair_make(Entity_t *relation, Entity_t *target);

#endif//FC_PAIR_H
