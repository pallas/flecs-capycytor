/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <flecs.h>
#include <assert.h>

#include "common.h"
#include "entity.h"
#include "iter.h"
#include "query.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *World_type = NULL;

typedef struct World_t {
    PyObject_HEAD
    ecs_world_t *world;
    bool active;
} World_t;

inline
ecs_world_t *
(to_World)(World_t *self, PyObject *other) {
    if (!PyObject_TypeCheck((PyObject *)self, World_type))
        return PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , World_type
            , (PyObject *)self
            ), NULL;

    if (!self->active) return (other
        ? PyErr_Format(PyExc_ReferenceError
            , "%R belongs to finalized %R"
            , other
            , (PyObject *)self
            )
        : PyErr_Format(PyExc_ReferenceError
            , "%R finalized"
            , (PyObject *)self
            )
        ), NULL;

    return self->world;
}

static PyObject*
World_new(PyTypeObject *type, PyObject *args, PyObject *kwargs) {
    World_t *self = (World_t *)PyType_GenericAlloc(World_type, 0);
    if (!self)
        return NULL;

    self->active = false;
    self->world = ecs_mini();
    if (self->world) {
        self->active = true;
        return (PyObject *)self;
    }

    Py_CLEAR(self);
    return PyErr_Format(PyExc_RuntimeError
        , "Failed to initialize %N"
        , World_type
        );
}

static PyObject*
World_enter(PyObject *self, PyObject *unused) {
    return Py_NewRef(self);
}

static PyObject*
World_exit(World_t *self, PyObject *unused) {
    if (self->active)
        self->active = false;

    Py_RETURN_NONE;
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

static void
test_system(ecs_iter_t *iter) {
    printf("thread=%lu stage=%d count=%d\n",
        PyThread_get_thread_ident(),
        ecs_stage_get_id(iter->world),
        iter->count
        );
}

static PyObject*
World_test(World_t *self, PyObject *unused) {
    ECS_IMPORT(self->world, FlecsPipeline);
    ECS_TAG(self->world, Test);

    ecs_entity_t system = ecs_entity(self->world, {
        .name = "TestSystem",
    });
    ecs_add_pair(self->world, system, EcsDependsOn, EcsOnUpdate);

    ecs_system_init(self->world, &(ecs_system_desc_t){
        .entity = system,
        .query.terms = {
            { .id = Test, }
        },
        .callback = test_system,
        .multi_threaded = true,
    });

    ecs_bulk_new_w_id(self->world, Test, 10000);
    ecs_set_threads(self->world, 10);
    ecs_progress(self->world, 0);
    ecs_set_threads(self->world, 1);

    Py_RETURN_NONE;
}

static PyObject*
World_entity(World_t *self, PyObject *unused) {
    ecs_entity_t entity = ecs_new(self->world);
    if (!entity)
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initalize %N in %R"
            , Entity_type
            , self
            );

    ecs_entity_t scope = ecs_get_scope(self->world);
    if (scope)
        ecs_add_pair(self->world, entity, EcsChildOf, scope);

    Entity_t *object = Entity_make(self, entity);
    if (object)
        return (PyObject *)object;

    ecs_delete(self->world, entity);
    return NULL;
}

static PyObject*
World_entity_id(World_t *self, PyObject *arg) {

    uint32_t value = 0;
    if (PyLong_AsUInt32(arg, &value))
        return NULL;

    ecs_id_t id = ecs_strip_generation(value);
    if (ecs_is_valid(self->world, id))
        return PyErr_Format(PyExc_ValueError
            , "%N #%S already alive in %R"
            , Entity_type
            , arg
            , self
            );

    ecs_entity_t entity = x_ecs_get_any(self->world, id) ?: id;
    ecs_make_alive(self->world, entity);

    if (!ecs_is_valid(self->world, entity))
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N #%S in %R"
            , Entity_type
            , arg
            , self
            );

    ecs_entity_t scope = ecs_get_scope(self->world);
    if (scope)
        ecs_add_pair(self->world, entity, EcsChildOf, scope);

    Entity_t *object = Entity_make(self, entity);
    if (object)
        return (PyObject *)object;

    ecs_delete(self->world, entity);
    return NULL;
}

static PyObject*
World_G_scope(World_t *self, void *closure) {
    ecs_entity_t entity = ecs_get_scope(self->world);

    if (entity)
        return (PyObject *)Entity_make(self, entity);

    Py_RETURN_NONE;
}

static int
World_S_scope(World_t *self, Entity_t *value, void *closure) {

    if (!value || Py_IsNone((PyObject *)value)) {
        ecs_set_scope(self->world, 0);
        return 0;
    }

    ecs_entity_t entity = to_Entity(self, value);
    if (!entity)
        return -1;

    ecs_set_scope(self->world, entity);
    return 0;
}

static PyObject*
World_query(World_t *self, PyObject *arg) {

    if (PyUnicode_Check(arg)) {
        const char *expr = PyUnicode_AsUTF8AndSize(arg, NULL);
        if (!expr)
            return NULL;

        ecs_query_t *query = ecs_query_init(self->world, &(ecs_query_desc_t){
                .expr = expr,
            });
        if (!query)
            return PyErr_Format(PyExc_ValueError
                , "Invalid query in %R: %S"
                , (PyObject *)self
                , arg
                );

        Query_t *object = Query_make(self, query);
        if (object)
            return (PyObject *)object;

        ecs_query_fini(query);
        return NULL;
    } else {
        return PyErr_Format(PyExc_TypeError
            , "Expected str, got %R"
            , arg
            );
    }
    Py_RETURN_NONE;
}

static int
World_lookup_entity(World_t *self, PyObject *key, ecs_entity_t *result) {
    if (PyObject_TypeCheck(key, Entity_type)) {
        *result = 0;
        return World_has_Entity(self, (Entity_t *)key);
    } if (PyLong_Check(key)) {
        uint64_t value = 0;
        if (PyLong_AsUInt64(key, &value))
            return -1;

        *result = ecs_get_alive(self->world, value);
        return 0 != *result;
    } else if (PyUnicode_Check(key)) {
        const char *name = PyUnicode_AsUTF8AndSize(key, NULL);
        if (!name)
            return -1;

        *result = ecs_lookup(self->world, name);
        return 0 != *result;
    } else {
        PyObject *iter = PyObject_GetIter(key);
        if (!iter) {
            PyErr_Format(PyExc_TypeError
                , "Expected int | str | iter[str], got %R"
                , key
                );
            return -1;
        }

        return fc_lookup_path_iter(self->world, 0, iter, result);
    }
}

static PyObject*
World_subscript(World_t *self, PyObject *key) {
    ecs_entity_t entity;
    switch (World_lookup_entity(self, key, &entity)) {
    case 1:
        return entity
            ? (PyObject *)Entity_make(self, entity)
            : Py_NewRef(key);
            ;

    case 0: PyErr_SetObject(PyExc_KeyError, key); /* fallthrough */
    case -1: return NULL;

    default: Py_UNREACHABLE();
    }
}

static int
World_contains(World_t *self, PyObject *key) {
    ecs_entity_t entity;
    return World_lookup_entity(self, key, &entity);
}

static PyObject *
World_iter(World_t *self) {
    ecs_iter_t iter = ecs_children(self->world, 0);
    return (PyObject *)Iter_make(self, (PyObject *)self, iter);
}

static PyMethodDef World_methods[] = {
    { "test", (PyCFunction)World_test, METH_NOARGS },
    { "__enter__", (PyCFunction)World_enter, METH_NOARGS },
    { "__exit__", (PyCFunction)World_exit, METH_VARARGS },
    { "entity", (PyCFunction)World_entity, METH_NOARGS },
    { "entity_id", (PyCFunction)World_entity_id, METH_O },
    { "query", (PyCFunction)World_query, METH_O },
    { NULL },
};

static PyGetSetDef World_getset[] = {
    { "scope", (getter)World_G_scope, (setter)World_S_scope },
    { NULL },
};

static /* const */ PySlot World_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.World"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS world"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(World_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT),
    PySlot_FUNC(Py_tp_new, (void (*)(void))World_new),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))World_dealloc),
    PySlot_FUNC(Py_mp_subscript, (void (*)(void))World_subscript),
    PySlot_FUNC(Py_sq_contains, (void (*)(void))World_contains),
    PySlot_FUNC(Py_tp_iter, (void (*)(void))World_iter),
    PySlot_STATIC_DATA(Py_tp_methods, World_methods),
    PySlot_STATIC_DATA(Py_tp_getset, World_getset),
    PySlot_END,
};

bool
register_World(PyObject *module) {
    World_type = (PyTypeObject *)PyType_FromSlots(World_slots);
    return PyModule_AddObjectRef(module, "World", (PyObject *)World_type) >= 0;
}

/**/
