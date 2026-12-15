/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <flecs.h>
#include <assert.h>

#include "entity.h"
#include "iter.h"
#include "query.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Query_type = NULL;

typedef struct Query_t {
    PyObject_HEAD
    World_t *world;
    ecs_query_t *query;
} Query_t;

inline
ecs_query_t *
(to_Query)(World_t *world, Query_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Query_type))
        return PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Query_type
            , (PyObject *)self
            ), NULL;

    if (world && !Py_Is((PyObject *)world, (PyObject *)self->world))
        return PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , self->world
            , (PyObject *)world
            ), NULL;

    return self->query;
}

inline
static ecs_world_t*
Query_to_World(Query_t *self) {
    return to_World(self->world, (PyObject *)self);
}

Query_t*
Query_make(World_t *world, ecs_query_t *query) {
    Query_t *self = (Query_t *)PyType_GenericAlloc(Query_type, 0);
    if (!self)
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initalize %N in %R"
            , Query_type
            , world
            ), NULL;

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->query = query;

    return self;
}

static void
Query_dealloc(Query_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Query_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    if (!to_World(self->world, NULL))
        PyErr_Clear();
    else if (self->query)
        ecs_query_fini(self->query);

    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}

static PyObject *
Query_str(Query_t *self) {
    char *str = ecs_query_str(self->query);
    PyObject *object = PyUnicode_FromString(str);
    ecs_os_free(str);
    return object;
}

static PyObject *
Query_iter(Query_t *self) {
    ecs_world_t *world = Query_to_World(self);
    if (!world)
        return NULL;

    ecs_iter_t iter = ecs_query_iter(world, self->query);
    return (PyObject *)Iter_make(self->world, (PyObject *)self, iter);
}

static Py_ssize_t
Query_length(Query_t *self) {
    ecs_world_t *world = Query_to_World(self);
    if (!world)
        return -1;

    return ecs_query_count(self->query).entities;
}

static int
Query_contains(Query_t *self, Entity_t *other) {
    ecs_world_t *world = Query_to_World(self);
    if (!world)
        return -1;

    ecs_entity_t entity = to_Entity(NULL, other);
    if (!entity)
        return -1;

    if (!World_has_Entity(self->world, other))
        return 0;

    if (!ecs_is_alive(world, entity))
        return 0;

    ecs_iter_t iter;
    if (!ecs_query_has(self->query, entity, &iter))
        return 0;

    ecs_iter_fini(&iter);
    return 1;
}

static int
Query_bool(Query_t *self) {
    ecs_world_t *world = Query_to_World(self);
    if (!world)
        return -1;

    return ecs_query_is_true(self->query);
}

static PyObject*
Query_G_plan(Query_t *self, void *closure) {
    ecs_world_t *world = Query_to_World(self);
    if (!world)
        return NULL;

    char *plan = ecs_query_plan(self->query);
    if (!plan)
        Py_RETURN_NONE;

    PyObject *object = PyUnicode_FromString(plan);
    ecs_os_free(plan);
    return object;
}

static PyMethodDef Query_methods[] = {
    { NULL },
};

static PyGetSetDef Query_getset[] = {
    { "plan", (getter)Query_G_plan },
    { NULL },
};

static /* const */ PySlot Query_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Query"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Query_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Query_dealloc),
    PySlot_FUNC(Py_tp_str, (void (*)(void))Query_str),
    PySlot_FUNC(Py_tp_iter, (void (*)(void))Query_iter),
    PySlot_FUNC(Py_sq_length, (void (*)(void))Query_length),
    PySlot_FUNC(Py_sq_contains, (void (*)(void))Query_contains),
    PySlot_FUNC(Py_nb_bool, (void (*)(void))Query_bool),
    PySlot_STATIC_DATA(Py_tp_methods, Query_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Query_getset),
    PySlot_END,
};

bool
register_Query(PyObject *module) {
    Query_type = (PyTypeObject *)PyType_FromSlots(Query_slots);
    return PyModule_AddObjectRef(module, "Query", (PyObject *)Query_type) >= 0;
}

/**/
