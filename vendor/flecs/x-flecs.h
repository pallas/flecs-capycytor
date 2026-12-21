/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef X_FLECS_H
#define X_FLECS_H
#include "flecs.h"

FLECS_API
ecs_entity_t x_ecs_get_any(
    const ecs_world_t *world,
    ecs_entity_t e);

FLECS_API const char* x_ecs_get_alias(const ecs_world_t *world, ecs_entity_t e);
FLECS_API ecs_entity_t x_ecs_lookup_alias(const ecs_world_t *world, const char *name);
FLECS_API ecs_id_t x_ecs_id_from_str(const ecs_world_t *world, const char *expr);

#ifndef ECS_GENERATION_SET
#  undef ECS_GENERATION_INC
#  define ECS_GENERATION_SET(e,g)       ((e & ~ECS_GENERATION_MASK) | ((0xFFFFull & (g)) << 32))
#  define ECS_GENERATION_INC(e)         ECS_GENERATION_SET(e, ECS_GENERATION(e) + 1)
#endif//ECS_GENERATION_SET

#endif//X_FLECS_H
