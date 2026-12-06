/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "flecs.c"
#include "x-flecs.h"

#ifndef flecs_entities_try_get_any
#  define flecs_entities_try_get_any(world, entity) flecs_entity_index_try_get_any(ecs_eis(world), entity)
#endif//flecs_entities_try_get_any

ecs_entity_t x_ecs_get_any(
    const ecs_world_t *world,
    ecs_entity_t entity)
{
    ecs_check(world != NULL, ECS_INVALID_PARAMETER, NULL);

    if (!entity) {
        return 0;
    }

    /* Make sure we're not working with a stage */
    world = ecs_get_world(world);
    flecs_check_exclusive_world_access_read(world);

    const ecs_record_t *r = flecs_entities_try_get_any(world, entity);
    if (r && r->dense <= flecs_entities_size(world)) {
        ecs_entity_t current = flecs_entities_ids(world)[r->dense - 1];
        if ((uint32_t)current == (uint32_t)entity) {
            return current;
        }
     }
error:
    return 0;
}

const char* x_ecs_get_alias(
    const ecs_world_t *world,
    ecs_entity_t entity)
{
    ecs_check(world != NULL, ECS_INVALID_PARAMETER, NULL);

    if (!entity) {
        return 0;
    }

    /* Make sure we're not working with a stage */
    world = ecs_get_world(world);
    flecs_check_exclusive_world_access_read(world);

    const EcsIdentifier *alias = ecs_get_pair(world, entity, EcsIdentifier, EcsAlias);

    return alias ? alias->value : NULL;

error:
    return NULL;
}

ecs_entity_t
x_ecs_lookup_alias(
    const ecs_world_t *world,
    const char *name)
{
    ecs_check(world != NULL, ECS_INVALID_PARAMETER, NULL);

    if (!name) {
        return 0;
    }

    /* Make sure we're not working with a stage */
    world = ecs_get_world(world);
    flecs_check_exclusive_world_access_read(world);

    return flecs_name_index_find(&world->aliases, name, 0, 0);
error:
    return 0;
}

/**/
