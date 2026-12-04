/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_WORLD_H
#define FC_WORLD_H
#include "types.h"

extern PyTypeObject *World_type;
bool register_World(PyObject *module);

ecs_world_t *to_World(PyObject *self);
#define to_World(SELF) ((SELF) ? (to_World)((SELF)) : NULL)

#endif//FC_WORLD_H
