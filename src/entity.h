/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_ENTITY_H
#define FC_ENTITY_H
#include "types.h"

#include <stdbool.h>

extern PyTypeObject *Entity_type;
bool register_Entity(PyObject *module);

bool World_has_Entity(World_t *world, Entity_t *entity);
ecs_entity_t to_Entity(World_t *world, Entity_t *self);
Entity_t *Entity_make(World_t *world, ecs_entity_t entity);

#endif//FC_ENTITY_H
