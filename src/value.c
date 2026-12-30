/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "value.h"

#include <assert.h>

#include "entity.h"
#include "x-flecs.h"

PyTypeObject *Value_type = NULL;

typedef struct Value_t {
    PyObject_HEAD
    Entity_t *relation;
    uint32_t value;
} Value_t;

Value_t *
Value_make(Entity_t *relation, uint32_t value) {
    Value_t *self = (Value_t *)PyType_GenericAlloc(Value_type, 0);
    if (!self) {
        PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N in %R"
            , Value_type
            , relation
            );
        return NULL;
    }

    self->relation = (Entity_t *)Py_NewRef((PyObject *)relation);
    self->value = value;

    return self;
}

static void
Value_dealloc(Value_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Value_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Py_CLEAR(self->relation);
    release((PyObject *)self);
    Py_CLEAR(type);
}

ecs_id_t
to_Value(World_t *world, Value_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Value_type)) {
        PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Value_type
            , (PyObject *)self
            );
        return 0;
    }

    ecs_entity_t relation = to_Entity(world, self->relation);
    return relation
        ? ecs_value_pair(relation, self->value)
        : 0
        ;
}

static PyObject *
Value_G_relation(Value_t *self, void *closure) {
    return Py_NewRef((PyObject *)self->relation);
}

static PyObject *
Value_G_value(Value_t *self, void *closure) {
    return PyLong_FromUInt32(self->value);
}

static PyObject*
Value_richcompare(Value_t *l, Value_t *r, int op) {
    if ((false
        || !PyObject_TypeCheck((PyObject *)l, Value_type)
        || !PyObject_TypeCheck((PyObject *)r, Value_type)
        )) Py_RETURN_NOTIMPLEMENTED;

    int related = PyObject_RichCompareBool(
        (PyObject *)l->relation,
        (PyObject *)r->relation,
        Py_EQ);
    if (related < 0)
        return NULL;

    if (related)
        Py_RETURN_RICHCOMPARE(l->value, r->value, op);

    switch (op) {
        case Py_EQ: Py_RETURN_FALSE;
        case Py_NE: Py_RETURN_TRUE;
        default: Py_RETURN_NOTIMPLEMENTED;
    }
}

static Py_hash_t
Value_hash(Value_t *self) {
    Py_hash_t hash = PyObject_Hash((PyObject *)self->relation);
    if (hash == -1)
        return -1;

    hash = (Py_uhash_t)hash * 1000003u + (Py_uhash_t)self->value;
    return hash != -1 ? hash : -2;
}

static PyObject*
Value_repr(Value_t *self) {
    return PyUnicode_FromFormat("<%T %S @ %llu>"
        , (PyObject *)self
        , (PyObject *)self->relation
        , (unsigned long long)self->value
        );
}

static PyObject*
Value_str(Value_t *self) {
    return PyUnicode_FromFormat("(%S, @%llu)"
        , (PyObject *)self->relation
        , (unsigned long long)self->value
        );
}

static PyMethodDef Value_methods[] = {
    { NULL },
};

static PyGetSetDef Value_getset[] = {
    { "relation", (getter)Value_G_relation },
    { "value", (getter)Value_G_value },
    { NULL },
};

static /* const */ PySlot Value_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Value"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS relationship-value"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Value_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Value_dealloc),
    PySlot_FUNC(Py_tp_hash, (void (*)(void))Value_hash),
    PySlot_FUNC(Py_tp_repr, (void (*)(void))Value_repr),
    PySlot_FUNC(Py_tp_richcompare, (void (*)(void))Value_richcompare),
    PySlot_FUNC(Py_tp_str, (void (*)(void))Value_str),
    PySlot_STATIC_DATA(Py_tp_methods, Value_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Value_getset),
    PySlot_END,
};

bool
register_Value(PyObject *module) {
    Value_type = (PyTypeObject *)PyType_FromSlots(Value_slots);
    return PyModule_AddObjectRef(module, "Value", (PyObject *)Value_type) >= 0;
}

/**/
