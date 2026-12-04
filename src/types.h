#pragma once
#ifndef FC_TYPES_H
#define FC_TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef struct _object PyObject;
typedef struct _typeobject PyTypeObject;

typedef struct ecs_world_t ecs_world_t;
typedef struct World_t World_t;

typedef uint64_t ecs_id_t;
typedef ecs_id_t ecs_entity_t;
typedef struct Entity_t Entity_t;

#endif//FC_TYPES_H
