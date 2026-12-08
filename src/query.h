/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_QUERY_H
#define FC_QUERY_H
#include "types.h"

extern PyTypeObject *Query_type;
bool register_Query(PyObject *module);

ecs_query_t *to_Query(World_t *world, Query_t *self);
#define to_Query(WORLD, SELF) ((SELF) ? (to_Query)((WORLD), (SELF)) : 0)

Query_t *Query_make(World_t *world, ecs_query_t *query);

#endif//FC_QUERY_H
