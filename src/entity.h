/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_ENTITY_H
#define FC_ENTITY_H
#include "types.h"

extern PyTypeObject *Entity_type;
bool register_Entity(PyObject *module);

ecs_entity_t to_Entity(World_t *world, Entity_t *self);
#define to_Entity(WORLD, SELF) ((SELF) ? (to_Entity)((WORLD), (SELF)) : 0)

PyObject* Entity_make(PyObject *world, ecs_entity_t entity);

#endif//FC_ENTITY_H
