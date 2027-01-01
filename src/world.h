/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_WORLD_H
#define FC_WORLD_H
#include "types.h"

extern PyTypeObject *World_type;
bool register_World(PyObject *module);

ecs_world_t *to_World(World_t *self);
int World_lookup_entity(World_t *self, PyObject *key, ecs_entity_t *result);

void World_pin(World_t *self);
void World_unpin(World_t *self);
bool World_pinned(World_t *self);
bool World_mutable(World_t *self);

ecs_id_t to_ID(World_t *self, PyObject *value);
PyObject *ID_make(World_t *self, ecs_id_t id);

bool World_get_pair(World_t *self, ecs_id_t id, ecs_entity_t *first, ecs_entity_t *second);

ecs_id_t World_valid_id(World_t *self, ecs_id_t id);
ecs_id_t World_id_by_name(World_t *self, PyObject *value);

ecs_entity_t World_valid_entity(World_t *self, ecs_entity_t entity);
ecs_entity_t World_entity_by_name(World_t *self, PyObject *value);
ecs_entity_t World_entity_by_index(World_t *self, PyObject *value);

const char *World_format_string(const World_t *self, ecs_id_t id);
bool World_prefer_childof(const World_t *self, ecs_entity_t entity);

#endif//FC_WORLD_H
