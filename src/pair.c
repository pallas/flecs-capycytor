/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "pair.h"

#include <assert.h>

#include "entity.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Pair_type = NULL;

typedef struct Pair_t {
    PyObject_HEAD
    Entity_t *relation;
    Entity_t *target;
} Pair_t;

Pair_t *
Pair_make(Entity_t *relation, Entity_t *target) {
    assert(PyObject_TypeCheck((PyObject *)relation, Entity_type));
    assert(PyObject_TypeCheck((PyObject *)relation, Entity_type));

    Pair_t *self = (Pair_t *)PyType_GenericAlloc(Pair_type, 0);
    if (!self)
        return NULL;

    self->relation = (Entity_t *)Py_NewRef((PyObject *)relation);
    self->target = (Entity_t *)Py_NewRef((PyObject *)target);

    return self;
}

static void
Pair_dealloc(Pair_t *self) {
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Py_CLEAR(self->relation);
    Py_CLEAR(self->target);
    release((PyObject *)self);
    Py_CLEAR(type);
}

ecs_id_t
to_Pair(World_t *world, Pair_t *self) {
    assert(!world || PyObject_TypeCheck((PyObject *)world, World_type));
    assert(PyObject_TypeCheck((PyObject *)self, Pair_type));

    ecs_entity_t relation = to_Entity(world, self->relation);
    if (!relation)
        return 0;

    ecs_entity_t target = to_Entity(world, self->target);
    if (!target)
        return 0;

    return ecs_pair(relation, target);
}

static PyObject *
Pair_G_relation(Pair_t *self, void *unused) {
    return Py_NewRef((PyObject *)self->relation);
}

static PyObject *
Pair_G_target(Pair_t *self, void *unused) {
    return Py_NewRef((PyObject *)self->target);
}

static PyObject*
Pair_richcompare(Pair_t *l, Pair_t *r, int op) {
    assert(PyObject_TypeCheck((PyObject *)l, Pair_type));
    if ((false
        /* || !PyObject_TypeCheck((PyObject *)l, Pair_type) */
        || !PyObject_TypeCheck((PyObject *)r, Pair_type)
        )) Py_RETURN_NOTIMPLEMENTED;

    int related = PyObject_RichCompareBool(
        (PyObject *)l->relation,
        (PyObject *)r->relation,
        Py_EQ);
    if (related < 0)
        return NULL;

    if (!related) switch (op) {
        case Py_EQ: Py_RETURN_FALSE;
        case Py_NE: Py_RETURN_TRUE;
        default: Py_RETURN_NOTIMPLEMENTED;
    }

    return PyObject_RichCompare(
        (PyObject *)l->target,
        (PyObject *)r->target,
        op);
}

static Py_hash_t
Pair_hash(Pair_t *self) {
    Py_hash_t relation = PyObject_Hash((PyObject *)self->relation);
    if (relation == -1)
        return -1;

    Py_hash_t target = PyObject_Hash((PyObject *)self->target);
    if (target == -1)
        return -1;

    Py_hash_t hash = (Py_uhash_t)relation * 1000003u + (Py_uhash_t)target;
    return hash != -1 ? hash : -2;
}

static PyObject*
Pair_repr(Pair_t *self) {
    return PyUnicode_FromFormat("<%T %S @ %S>"
        , (PyObject *)self
        , (PyObject *)self->relation
        , (PyObject *)self->target
        );
}

static PyObject*
Pair_str(Pair_t *self) {
    return PyUnicode_FromFormat("[%S, %S]"
        , (PyObject *)self->relation
        , (PyObject *)self->target
        );
}

static PyMethodDef Pair_methods[] = {
    { NULL },
};

static PyGetSetDef Pair_getset[] = {
    { "relation", (getter)Pair_G_relation },
    { "target", (getter)Pair_G_target },
    { NULL },
};

static /* const */ PySlot Pair_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Pair"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS relationship-value"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Pair_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Pair_dealloc),
    PySlot_FUNC(Py_tp_hash, (void (*)(void))Pair_hash),
    PySlot_FUNC(Py_tp_repr, (void (*)(void))Pair_repr),
    PySlot_FUNC(Py_tp_richcompare, (void (*)(void))Pair_richcompare),
    PySlot_FUNC(Py_tp_str, (void (*)(void))Pair_str),
    PySlot_STATIC_DATA(Py_tp_methods, Pair_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Pair_getset),
    PySlot_END,
};

bool
register_Pair(PyObject *module) {
    Pair_type = (PyTypeObject *)PyType_FromSlots(Pair_slots);
    return PyModule_AddObjectRef(module, "Pair", (PyObject *)Pair_type) >= 0;
}

/**/
