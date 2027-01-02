/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "iter.h"

#include <assert.h>

#include "buffer.h"
#include "entity.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Iter_type = NULL;

typedef struct Iter_t {
    PyObject_HEAD
    World_t *world;
    PyObject *owner;
    ecs_iter_t iter;
    int32_t row;
    int32_t batch;
} Iter_t;

ecs_iter_t *
to_Iter(World_t *world, Iter_t *self) {
    assert(!world || PyObject_TypeCheck((PyObject *)world, World_type));
    assert(PyObject_TypeCheck((PyObject *)self, Iter_type));

    if (world && !Py_Is((PyObject *)world, (PyObject *)self->world)) {
        PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , (PyObject *)self->world
            , (PyObject *)world
            );
        return NULL;
    }

    return &self->iter;
}

Iter_t*
Iter_make(World_t *world, PyObject *owner, ecs_iter_t iter) {
    assert(PyObject_TypeCheck((PyObject *)world, World_type));

    Iter_t *self = (Iter_t *)PyType_GenericAlloc(Iter_type, 0);
    if (!self)
        return NULL;

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->owner = iter.next ? Py_NewRef(owner) : NULL;
    self->iter = iter;
    self->row = 0;
    self->batch = 0;

    World_pin(self->world);
    return self;
}

inline
static void
Iter_reset(Iter_t *self) {
    if (self->owner)
        ecs_iter_fini(&self->iter);
    Py_CLEAR(self->owner);

    if (self->world)
        World_unpin(self->world);
    Py_CLEAR(self->world);
}

static void
Iter_dealloc(Iter_t *self) {
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Iter_reset(self);

    release((PyObject *)self);
    Py_CLEAR(type);
}


static PyObject *
Iter_iternext(Iter_t *self) {
    if (!self->owner || !self->world)
        return NULL;

    if (!self->row || self->row >= self->iter.count) {
        if (!self->iter.next || !ecs_iter_next(&self->iter)) {
            Py_CLEAR(self->owner); /* already fini */
            Iter_reset(self);
            return NULL;
        }

        ++self->batch;
        self->row = !self->iter.count;
        if (!self->iter.count)
            Py_RETURN_NONE;
    }

    Entity_t *entity = Entity_make(self->world, self->iter.entities[self->row++]);
    if (entity)
        return (PyObject *)entity;

    Iter_reset(self);
    return NULL;
}

static PyObject *
Iter_G_entity(Iter_t *self, void *unused) {
    if (!self->owner || !self->world || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    return self->iter.count
        ? (PyObject *)Entity_make(self->world, self->iter.entities[self->row - 1])
        : Py_NewRef(Py_None)
        ;
}

static PyObject *
Iter_G_ids(Iter_t *self, void *unused) {
    if (!self->owner || !self->world || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    if (!(self->iter.flags & EcsIterIsValid))
        return PyTuple_New(0);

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
Iter_G_sources(Iter_t *self, void *unused) {
    if (!self->owner || !self->world || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    if (!(self->iter.flags & EcsIterIsValid))
        return PyTuple_New(0);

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
    if (!self->owner || !self->world || !self->row)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    assert(0 < self->row && self->row <= (self->iter.count ? self->iter.count : 1));

    if (PyIndex_Check(key)) {
        Py_ssize_t index = PyNumber_AsSsize_t(key, PyExc_IndexError);
        if (index == -1 && PyErr_Occurred())
            return NULL;

        int8_t count = self->iter.field_count;
        if (index < 0)
            index += count;

        if (index < 0 || index >= count)
            return PyErr_Format(PyExc_IndexError
                , "Index %R out of range"
                , key
                );

        if (!ecs_field_is_set(&self->iter, index))
            Py_RETURN_NONE;

        size_t size = ecs_field_size(&self->iter, index);
        if (!size)
            Py_RETURN_NONE;

        ecs_entity_t source = ecs_field_src(&self->iter, index);
        if (!source && self->iter.count)
            source = self->iter.entities[self->row - 1];
        else if (!source)
            Py_RETURN_NONE;

        ecs_id_t field = ecs_field_id(&self->iter, index);
        const void *data = ecs_get_id(self->iter.world, source, field);
        if (!data)
            Py_RETURN_NONE;

        return Buffer_make_dense(self->world
            , (void *)data
            , (Py_ssize_t)size
            , 1 /* records */
            , ecs_field_is_readonly(&self->iter, index)
            , World_format_string(self->world, field)
            );
    }

    if (!PyUnicode_Check(key))
        return PyErr_Format(PyExc_TypeError
            , "Expected str | int, got %R"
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

static PyObject *
Iter_field(World_t *world, Iter_t *self, int8_t index) {
    if (!ecs_field_is_set(&self->iter, index))
        Py_RETURN_NONE;

    size_t size = ecs_field_size(&self->iter, index);
    if (!size)
        Py_RETURN_NONE;

    ecs_id_t id = ecs_field_id(&self->iter, index);
    const char *format = World_format_string(world, id);

    Py_ssize_t count = self->iter.count;

    bool shared = !ecs_field_is_self(&self->iter, index);
    bool sparse = self->iter.row_fields & (1ull << index);
    bool readonly = ecs_field_is_readonly(&self->iter, index);

    if (shared) {
        if (!count)
            count = 1;
        void *data = sparse
            ? ecs_field_at_w_size(&self->iter, size, index, 0)
            : ecs_field_w_size(&self->iter, size, index);
            ;
        return Buffer_make_shared(world, data, size, count, readonly, format);
    } else if (!sparse) {
        void *data = sparse
            ? ecs_field_at_w_size(&self->iter, size, index, 0)
            : ecs_field_w_size(&self->iter, size, index);
            ;
        return Buffer_make_dense(world, data, size, count, readonly, format);
    }

    void **rows = NULL;
    PyObject *view = Buffer_make_sparse(world, &rows, size, count, readonly, format);
    if (!view)
        return NULL;

    for (Py_ssize_t i = 0; i < count; ++i)
        rows[i] = ecs_field_at_w_size(&self->iter, size, index, i);

    return view;
}

static PyObject *
Iter_batch(Iter_t *self, PyObject *callee) {
    if (!self->owner || !self->world)
        return PyErr_Format(PyExc_ValueError
            , "No current result"
            );

    if (!PyCallable_Check(callee))
        return PyErr_Format(PyExc_TypeError
            , "Expected callable, got %R"
            , callee
            );

    if (self->batch)
        return PyErr_Format(PyExc_RuntimeError
            , "Iterator %R partially consumed"
            , self
            );

    PyObject *argv[FLECS_TERM_COUNT_MAX];
    while (self->owner && self->iter.next && ecs_iter_next(&self->iter)) {
        ++self->batch;

        int8_t count = self->iter.field_count;
        for (int i = 0 ; i < count ; ++i) {
            argv[i] = Iter_field(self->world, self, i);
            if (!argv[i]) {
                while (i)
                    Py_DECREF(argv[--i]);
                goto bail;
            }
        }

        PyObject *result = PyObject_Vectorcall(callee, argv, count, NULL);

        for (int i = 0 ; i < count ; ++i)
            Py_DECREF(argv[i]);

        if (!result)
            goto bail;

        Py_DECREF(result);
    }

    Py_CLEAR(self->owner); /* already fini */
    Iter_reset(self);
    Py_RETURN_NONE;

bail:
    Iter_reset(self);
    return NULL;
}

static int
Iter_bool(Iter_t *self) {
    bool truthiness = self->owner
        ? ecs_iter_is_true(&self->iter)
        : false
        ;
    Py_CLEAR(self->owner); /* already fini */
    Iter_reset(self);
    return truthiness;
}

static PyMethodDef Iter_methods[] = {
    { "batch", (PyCFunction)Iter_batch, METH_O },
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
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS iterator"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Iter_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Iter_dealloc),
    PySlot_FUNC(Py_nb_bool, (void (*)(void))Iter_bool),
    PySlot_FUNC(Py_mp_subscript, (void (*)(void))Iter_subscript),
    PySlot_FUNC(Py_tp_iternext, (void (*)(void))Iter_iternext),
    PySlot_FUNC(Py_tp_iter, PyObject_SelfIter),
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
