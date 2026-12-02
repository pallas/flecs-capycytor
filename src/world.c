/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <flecs.h>

#include "world.h"

typedef struct {
    PyObject_HEAD
    ecs_world_t *world;
} World_t;

static PyObject*
World_new(PyTypeObject *type, PyObject *args, PyObject *kwargs) {
    allocfunc alloc = (allocfunc)PyType_GetSlot(type, Py_tp_alloc);
    World_t *self = (World_t *)alloc(type, 0);
    if (!self)
        return NULL;

    self->world = ecs_mini();
    if (self->world)
        return (PyObject *)self;

    PyErr_SetString(PyExc_RuntimeError, "ecs_mini failed");
    Py_CLEAR(self);
    return NULL;
}

static void
World_dealloc(World_t *self) {
    if (self->world)
        ecs_fini(self->world);

    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);
    release((PyObject *)self);
    Py_CLEAR(type);
}

static PyMethodDef World_methods[] = {
    { NULL },
};

static /* const */ PySlot World_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.World"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS world"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(World_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT),
    PySlot_FUNC(Py_tp_new, (void (*)(void))World_new),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))World_dealloc),
    PySlot_STATIC_DATA(Py_tp_methods, World_methods),
    PySlot_END,
};

bool
register_World(PyObject *module) {
    return PyModule_Add(module, "World", PyType_FromSlots(World_slots)) >= 0;
}

/**/
