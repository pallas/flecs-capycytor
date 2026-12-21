/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

#include <assert.h>

#include "entity.h"
#include "iter.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Iter_type = NULL;

typedef struct Iter_t {
    PyObject_HEAD
    World_t *world;
    PyObject *owner;
    ecs_iter_t iter;
    int32_t row;
} Iter_t;

ecs_iter_t *
to_Iter(World_t *world, Iter_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Iter_type)) {
        PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Iter_type
            , (PyObject *)self
            );
        return NULL;
    }

    if (world && !Py_Is((PyObject *)world, (PyObject *)self->world)) {
        PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , self->world
            , (PyObject *)world
            );
        return NULL;
    }

    return &self->iter;
}

inline
static ecs_world_t*
Iter_to_World(Iter_t *self) {
    return to_World(self->world, (PyObject *)self);
}

Iter_t*
Iter_make(World_t *world, PyObject *owner, ecs_iter_t iter) {
    Iter_t *self = (Iter_t *)PyType_GenericAlloc(Iter_type, 0);
    if (!self) {
        PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N in %R"
            , Iter_type
            , world
            );
        return NULL;
    }

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->owner = iter.next ? Py_NewRef(owner) : NULL;
    self->iter = iter;
    self->row = 0;

    return self;
}

static void
Iter_dealloc(Iter_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Iter_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    if (self->owner)
        ecs_iter_fini(&self->iter);

    Py_CLEAR(self->owner);
    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}


static PyObject *
Iter_iternext(Iter_t *self) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        goto bail;

    if (!self->owner)
        return NULL;

    while (false
        || !(self->iter.flags & EcsIterIsValid)
        || self->row >= self->iter.count
        ) {

        if (!ecs_iter_next(&self->iter)) {
            Py_CLEAR(self->owner);
            return NULL;
        }

        self->row = !self->iter.count;
        if (!self->iter.count)
            Py_RETURN_NONE;
    }

    Entity_t *entity = Entity_make(self->world, self->iter.entities[self->row++]);
    if (!entity)
        goto bail;

    return (PyObject *)entity;

bail:
    if (self->owner)
        ecs_iter_fini(&self->iter);

    Py_CLEAR(self->owner);
    return NULL;
}

static PyObject *
Iter_G_entity(Iter_t *self, void *closure) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        return NULL;

    if (!self->owner || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(self->iter.flags & EcsIterIsValid);
    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    return self->iter.count
        ? (PyObject *)Entity_make(self->world, self->iter.entities[self->row - 1])
        : Py_NewRef(Py_None)
        ;
}

static PyObject *
Iter_G_ids(Iter_t *self, void *closure) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        return NULL;

    if (!self->owner || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(self->iter.flags & EcsIterIsValid);
    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    int8_t count = self->iter.field_count;
    PyObject *object = PyTuple_New(count);
    if (!object)
        return NULL;

    for (int8_t i = 0; i < count; ++i) {
        ecs_id_t id = ecs_field_id(&self->iter, i);
        PyObject *item = ID_make(self->world, id);
        if (!item || PyTuple_SetItem(object, i, item)) {
            Py_DECREF(object);
            return NULL;
        }
    }

    return object;
}

static PyObject *
Iter_G_sources(Iter_t *self, void *closure) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        return NULL;

    if (!self->owner || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(self->iter.flags & EcsIterIsValid);
    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    int8_t count = self->iter.field_count;
    PyObject *object = PyTuple_New(count);
    if (!object)
        return NULL;

    PyObject *entity = NULL;
    for (int8_t i = 0; i < count; ++i) {
        PyObject *item = NULL;
        if (!ecs_field_is_set(&self->iter, i)) {
            item = Py_NewRef(Py_None);
        } else {
            ecs_entity_t id = ecs_field_src(&self->iter, i);
            if (id) {
                item = (PyObject *)Entity_make(self->world, id);
            } else if (entity) {
                item = Py_NewRef(entity);
            } else if (self->iter.count) {
                id = self->iter.entities[self->row - 1];
                entity = (PyObject *)Entity_make(self->world, id);
                item = Py_XNewRef(entity);
            } else {
                item = Py_NewRef(Py_None);
            }
        }
        if (!item || PyTuple_SetItem(object, i, item)) {
            Py_XDECREF(entity);
            Py_DECREF(object);
            return NULL;
        }
    }

    Py_XDECREF(entity);
    return object;
}

static PyObject *
Iter_subscript(Iter_t *self, PyObject *key) {
    ecs_world_t *world = Iter_to_World(self);
    if (!world)
        return NULL;

    if (!self->owner || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(self->iter.flags & EcsIterIsValid);
    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    if (!PyUnicode_Check(key))
        return PyErr_Format(PyExc_TypeError
            , "Expected str, got %R"
            , key
            );

    const char *name = fc_as_utf8(key);
    if (!name)
        return NULL;

    const ecs_query_t *query = self->iter.query;

    if (!query || *name == '_')
        return fc_key_error(key);

    int32_t var = ecs_query_find_var(query, name);
    if (var < 0)
        return fc_key_error(key);

    if (!strcmp(name, "this"))
        return self->iter.count
            ? (PyObject *)Entity_make(self->world, self->iter.entities[self->row - 1])
            : Py_NewRef(Py_None)
            ;

    if (!ecs_query_var_is_entity(query, var))
        return fc_key_error(key);

    ecs_entity_t id = ecs_iter_get_var(&self->iter, var);
    if (!id || id == EcsWildcard)
        Py_RETURN_NONE;

    return (PyObject *)Entity_make(self->world, id);
}

static PyMethodDef Iter_methods[] = {
    { NULL },
};

static PyGetSetDef Iter_getset[] = {
    { "entity", (getter)Iter_G_entity },
    { "ids", (getter)Iter_G_ids },
    { "sources", (getter)Iter_G_sources },
    { NULL },
};

static /* const */ PySlot Iter_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Iter"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Iter_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Iter_dealloc),
    PySlot_FUNC(Py_mp_subscript, (void (*)(void))Iter_subscript),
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
