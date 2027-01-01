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

typedef struct ecs_iter_t ecs_iter_t;
typedef struct Iter_t Iter_t;

typedef struct ecs_query_t ecs_query_t;
typedef struct ecs_query_desc_t ecs_query_desc_t;
typedef struct Query_t Query_t;

typedef struct Buffer_t Buffer_t;
typedef struct Pair_t Pair_t;
typedef struct Value_t Value_t;

#endif//FC_TYPES_H
