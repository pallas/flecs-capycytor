/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_WORLD_H
#define FC_WORLD_H
#include "types.h"

extern PyTypeObject *World_type;
bool register_World(PyObject *module);

ecs_world_t *to_World(World_t *self, PyObject *other);
int World_lookup_entity(World_t *self, PyObject *key, ecs_entity_t *result);

ecs_id_t to_ID(World_t *self, PyObject *value);
PyObject *ID_make(World_t *self, ecs_id_t id);

#endif//FC_WORLD_H
