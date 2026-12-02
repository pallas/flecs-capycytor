/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <flecs.h>
#include <assert.h>

#include "entity.h"
#include "world.h"

static PyTypeObject *Entity_type = NULL;

typedef struct Entity_t {
    PyObject_HEAD
    PyObject *world;
    ecs_id_t id;
} Entity_t;

inline
ecs_id_t
(to_Entity)(PyObject *self) {
    return (self && PyObject_TypeCheck(self, Entity_type))
        ? ((Entity_t *)self)->id
        : 0;
}

PyObject*
Entity_make(PyObject *world, ecs_id_t id) {
    Entity_t *self = (Entity_t *)PyType_GenericAlloc(Entity_type, 0);
    if (!self)
        return NULL;

    self->world = Py_NewRef(world);
    self->id = id;

    return (PyObject *)self;
}

static void
Entity_dealloc(Entity_t *self) {
    assert(PyType_TypeCheck((PyObject *)self, Entity_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    ecs_world_t *world = to_World(self->world);
    if (world)
        ecs_delete(world, self->id);

    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}

static PyObject*
Entity_id(Entity_t *self, PyObject *unused) {
    return PyLong_FromUnsignedLongLong(self->id);
}

#define CHECK_TO_WORLD(self) ({ \
    Entity_t *__self = (self); \
    ecs_world_t *__world = to_World(__self->world); \
    if (!__world) return PyErr_Format(PyExc_ReferenceError \
        , "%R belongs to finalized world %R" \
        , __self \
        , __self->world \
        ); \
    __world; \
})

static PyObject*
Entity_clear(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = CHECK_TO_WORLD(self);
    ecs_clear(world, self->id);
    return Py_NewRef((PyObject *)self);
}

static PyObject*
Entity_is_alive(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = to_World(self->world);
    return PyBool_FromLong(world && ecs_is_alive(world, self->id));
}

static PyObject*
Entity_delete(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = to_World(self->world);
    if (world) {
        ecs_delete(world, self->id);
        Py_CLEAR(self->world);
    }

    Py_RETURN_NONE;
}

#undef CHECK_TO_WORLD

static PyMethodDef Entity_methods[] = {
    { "id", (PyCFunction)Entity_id, METH_NOARGS },
    { "clear", (PyCFunction)Entity_clear, METH_NOARGS },
    { "is_alive", (PyCFunction)Entity_is_alive, METH_NOARGS },
    { "delete", (PyCFunction)Entity_delete, METH_NOARGS },
    { NULL },
};

static /* const */ PySlot Entity_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Entity"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Entity_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Entity_dealloc),
    PySlot_STATIC_DATA(Py_tp_methods, Entity_methods),
    PySlot_END,
};

bool
register_Entity(PyObject *module) {
    Entity_type = (PyTypeObject *)PyType_FromSlots(Entity_slots);
    return PyModule_AddObjectRef(module, "Entity", (PyObject *)Entity_type) >= 0;
}

/**/
