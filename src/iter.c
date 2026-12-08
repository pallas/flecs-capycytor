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

PyTypeObject *Iter_type = NULL;

typedef struct Iter_t {
    PyObject_HEAD
    World_t *world;
    Query_t *query;
    ecs_iter_t iter;
    int32_t row;
} Iter_t;

inline
ecs_iter_t *
(to_Iter)(World_t *world, Iter_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Iter_type))
        return PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Iter_type
            , (PyObject *)self
            ), NULL;

    if (world && !Py_Is((PyObject *)world, (PyObject *)self->world))
        return PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , self->world
            , (PyObject *)world
            ), NULL;

    return &self->iter;
}

inline
static ecs_world_t*
Iter_to_World(Iter_t *self) {
    return to_World(self->world, (PyObject *)self);
}

Iter_t*
Iter_make(World_t *world, Query_t *query, ecs_iter_t iter) {
    Iter_t *self = (Iter_t *)PyType_GenericAlloc(Iter_type, 0);
    if (!self)
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initalize %N in %R"
            , Iter_type
            , world
            ), NULL;

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->query = (Query_t *)Py_NewRef((PyObject *)query);
    self->iter = iter;
    self->row = 0;

    return self;
}

static void
Iter_dealloc(Iter_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Iter_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    if (self->query)
        ecs_iter_fini(&self->iter);

    Py_CLEAR(self->query);
    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}


static PyObject *
Iter_iternext(Iter_t *self) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        goto bail;

    if (!self->query)
        return NULL;

    if (self->row >= self->iter.count) {
        if (!ecs_query_next(&self->iter)) {
            Py_CLEAR(self->query);
            return NULL;
        }

        self->row = 0;
    }

    Entity_t *entity = Entity_make(self->world, self->iter.entities[self->row++]);
    if (!entity)
        goto bail;

    return (PyObject *)entity;

bail:
    if (self->query)
        ecs_iter_fini(&self->iter);

    Py_CLEAR(self->query);
    return NULL;
}

static PyMethodDef Iter_methods[] = {
    { NULL },
};

static PyGetSetDef Iter_getset[] = {
    { NULL },
};

static /* const */ PySlot Iter_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Iter"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Iter_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Iter_dealloc),
    PySlot_FUNC(Py_tp_iter, PyObject_SelfIter),
    PySlot_FUNC(Py_tp_iternext, (void (*)(void))Iter_iternext),
    PySlot_STATIC_DATA(Py_tp_methods, Iter_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Iter_getset),
    PySlot_END,
};

bool
register_Iter(PyObject *module) {
    Iter_type = (PyTypeObject *)PyType_FromSlots(Iter_slots);
    return PyModule_AddObjectRef(module, "Iter", (PyObject *)Iter_type) >= 0;
}

/**/
