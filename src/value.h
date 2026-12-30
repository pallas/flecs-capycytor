/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_VALUE_H
#define FC_VALUE_H
#include "types.h"

extern PyTypeObject *Value_type;
bool register_Value(PyObject *module);

ecs_id_t to_Value(World_t *world, Value_t *self);
Value_t *Value_make(Entity_t *entity, uint32_t value);

#endif//FC_VALUE_H
