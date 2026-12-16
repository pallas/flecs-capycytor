/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_COMMON_H
#define FC_COMMON_H
#include "types.h"

int fc_lookup_path_iter(ecs_world_t *world, ecs_entity_t entity, PyObject *iter, ecs_entity_t *result);
const char * fc_as_utf8(PyObject *value);

#endif//FC_COMMON_H
