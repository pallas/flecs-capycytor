/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>
#include <flecs.h>
#include <assert.h>

#include "entity.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Entity_type = NULL;

typedef struct Entity_t {
    PyObject_HEAD
    World_t *world;
    ecs_entity_t entity;
} Entity_t;

inline
ecs_entity_t
(to_Entity)(World_t *world, Entity_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Entity_type))
        return PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Entity_type
            , (PyObject *)self
            ), 0;

    if (world && !Py_Is((PyObject *)world, (PyObject *)self->world))
        return PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , self->world
            , (PyObject *)world
            ), 0;

    if (world && !ecs_is_alive(to_World(world), self->entity)) {
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , (PyObject *)world
            ), 0;
    }

    return self->entity;
}

Entity_t*
Entity_make(World_t *world, ecs_entity_t entity) {
    Entity_t *self = (Entity_t *)PyType_GenericAlloc(Entity_type, 0);
    if (!self)
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initalize %N in %R"
            , Entity_type
            , world
            ), NULL;

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->entity = entity;

    return self;
}

static void
Entity_dealloc(Entity_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Entity_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}

#define CHECK_TO_WORLD(self) ({ \
    Entity_t *__self = (self); \
    ecs_world_t *__world = to_World((World_t *)__self->world); \
    if (!__world) return (void*)PyErr_Format(PyExc_ReferenceError \
        , "%R belongs to finalized %R" \
        , __self \
        , __self->world \
        ); \
    __world; \
})

static ecs_world_t*
check_to_world(Entity_t *self) {
    return CHECK_TO_WORLD(self);
}

static PyObject*
Entity_clear(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = CHECK_TO_WORLD(self);
    ecs_clear(world, self->entity);
    return Py_NewRef((PyObject *)self);
}

static PyObject*
Entity_delete(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = to_World((World_t *)self->world);
    if (world) {
        ecs_delete(world, self->entity);
        Py_CLEAR(self->world);
    }

    Py_RETURN_NONE;
}

static PyObject*
Entity_G_id(Entity_t *self, void *closure) {
    return PyLong_FromUnsignedLongLong(ecs_strip_generation(self->entity));
}

static PyObject*
Entity_G_version(Entity_t *self, void *closure) {
    return PyLong_FromUnsignedLongLong(ecs_get_version(self->entity));
}

static int
Entity_S_version(Entity_t *self, PyObject *value, void *closure) {
    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    uint32_t version = 0;
    if (PyLong_AsUInt32(value, &version))
        return ~0;

    if (!ecs_is_alive(world, self->entity))
        return ~(uintptr_t)PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    self->entity = ECS_GENERATION_SET(self->entity, version);
    ecs_set_version(world, self->entity);
    return 0;
}

static PyObject*
Entity_G_valid(Entity_t *self, void *closure) {
    ecs_world_t *world = to_World((World_t *)self->world);
    return (PyBool_FromLong(true
        && world
        && ecs_is_valid(world, self->entity)
        ));
}

static PyObject*
Entity_G_alive(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);
    return PyBool_FromLong(ecs_is_alive(world, self->entity));
}

static PyObject*
Entity_G_exists(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);
    return PyBool_FromLong(world && ecs_exists(world, self->entity));
}

static PyObject*
Entity_G_enabled(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);
    return (PyBool_FromLong(true
        && world
        && ecs_is_alive(world, self->entity)
        && !ecs_has_id(world, self->entity, EcsDisabled)
        ));
}

static int
Entity_S_enabled(Entity_t *self, PyObject *value, void *closure) {
    if (!value)
        return ~(uintptr_t)PyErr_Format(PyExc_TypeError
            , "Cannot delete `enabled` from %R in %R"
            , (PyObject *)self
            , self->world
            );

    int enable = PyObject_IsTrue(value);
    if (enable < 0)
        return -1;

    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    ecs_enable(world, self->entity, enable);
    return 0;
}

static PyObject*
Entity_G_name(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    const char *name = ecs_get_name(world, self->entity);
    if (name)
        return PyUnicode_FromString(name);

    Py_RETURN_NONE;
}

static int
Entity_S_name(Entity_t *self, PyObject *value, void *closure) {
    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    if (!ecs_is_alive(world, self->entity))
        return ~(uintptr_t)PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    if (!value || Py_IsNone(value)) {
        ecs_set_name(world, self->entity, NULL);
    } else {
        const char *name = PyUnicode_AsUTF8AndSize(value, NULL);
        if (!name)
            return ~0;

        ecs_entity_t parent = ecs_get_parent(world, self->entity);
        ecs_entity_t entity = ecs_lookup_child(world, parent, name);

        if (!entity) {
            ecs_set_name(world, self->entity, name);
        } else if (entity != self->entity) {
            char *path = ecs_get_path(world, entity);
            PyErr_Format(PyExc_ValueError
                , "Cannot set %R name to %U, owned by .%s in %R"
                , self
                , value
                , path ?: name
                , self->world
                );
            ecs_os_free(path);
            return ~0;
        }
    }

    return 0;
}

static PyObject*
Entity_G_alias(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    const char *alias = x_ecs_get_alias(world, self->entity);
    if (alias)
        return PyUnicode_FromString(alias);

    Py_RETURN_NONE;
}

static int
Entity_S_alias(Entity_t *self, PyObject *value, void *closure) {
    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    if (!ecs_is_alive(world, self->entity))
        return ~(uintptr_t)PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    if (!value || Py_IsNone(value)) {
        ecs_set_alias(world, self->entity, NULL);
    } else {
        const char *alias = PyUnicode_AsUTF8AndSize(value, NULL);
        if (!alias)
            return ~0;

        ecs_entity_t entity = x_ecs_lookup_alias(world, alias);

        if (!entity) {
            ecs_set_alias(world, self->entity, alias);
        } else if (entity != self->entity) {
            char *path = ecs_get_path(world, entity);
            PyErr_Format(PyExc_ValueError
                , "Cannot set %R alias to %U, owned by .%s in %R"
                , self
                , value
                , path ?: alias
                , self->world
                );
            ecs_os_free(path);
            return ~0;
        }
    }

    return 0;
}

static PyObject*
Entity_G_parent(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    ecs_entity_t parent = ecs_get_parent(world, self->entity);
    if (parent)
        return (PyObject *)Entity_make(self->world, parent);

    Py_RETURN_NONE;
}

static ecs_entity_t
Entity_name_collision(ecs_world_t *world, Entity_t *self, Entity_t *at) {
    const char *name = ecs_get_name(world, self->entity);
    if (!name)
        return 0;

    ecs_entity_t other = ecs_lookup_child(world, at ? at->entity : 0, name);
    if (!other || other == self->entity)
        return 0;

    char *path = ecs_get_path(world, other);
    PyErr_Format(PyExc_ValueError
        , "Cannot reparent %R to %R, name collision with %s in %R"
        , self
        , at
        , path ?: name
        , self->world
        );
    ecs_os_free(path);
    return ~0;
}

static int
Entity_S_parent(Entity_t *self, Entity_t *value, void *closure) {
    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    if (!ecs_is_alive(world, self->entity))
        return ~(uintptr_t)PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    if (!value || Py_IsNone((PyObject *)value)) {
        if (Entity_name_collision(world, self, value))
            return ~0;

        ecs_remove_pair(world, self->entity, EcsChildOf, EcsWildcard);
        return 0;
    } else {
        ecs_entity_t parent = to_Entity((World_t *)self->world, value);
        if (!parent)
            return ~0;

        if (Entity_name_collision(world, self, value))
            return ~0;

        for (ecs_entity_t i = value->entity ; i ; i = ecs_get_parent(world, i))
            if (i == self->entity)
                return ~(uintptr_t)PyErr_Format(PyExc_ValueError
                    , "%R is an ancestor of %R in %R"
                    , self
                    , value
                    , self->world
                    );

        ecs_add_pair(world, self->entity, EcsChildOf, value->entity);
        return 0;
    }
}

static PyObject*
Entity_G_path(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    // TODO: use PyUnicodeWriter post 3.16
    char *path = ecs_get_path(world, self->entity);
    if (path) {
        PyObject *object = PyUnicode_FromString(path);
        ecs_os_free(path);
        return object;
    }

    Py_RETURN_NONE;
}

static PyObject*
Entity_G_symbol(Entity_t *self, void *closure) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    const char *symbol = ecs_get_symbol(world, self->entity);
    if (symbol)
        return PyUnicode_FromString(symbol);

    Py_RETURN_NONE;
}

static int
Entity_S_symbol(Entity_t *self, PyObject *value, void *closure) {
    ecs_world_t *world = check_to_world(self);
    if (!world)
        return ~0;

    if (!ecs_is_alive(world, self->entity))
        return ~(uintptr_t)PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    if (!value || Py_IsNone(value)) {
        ecs_set_symbol(world, self->entity, NULL);
    } else {
        const char *symbol = PyUnicode_AsUTF8AndSize(value, NULL);
        if (!symbol)
            return ~0;

        ecs_entity_t entity = ecs_lookup_symbol(world, symbol, false, false);

        if (!entity) {
            ecs_set_symbol(world, self->entity, symbol);
        } else if (entity != self->entity) {
            char *path = ecs_get_path(world, entity);
            PyErr_Format(PyExc_ValueError
                , "Cannot set %R symbol to %U, owned by .%s in %R"
                , self
                , value
                , path ?: symbol
                , self->world
                );
            ecs_os_free(path);
            return ~0;
        }
    }

    return 0;
}

static PyObject*
Entity_richcompare(Entity_t *l, Entity_t *r, int op) {
    if ((false
        || !PyObject_TypeCheck((PyObject *)l, Entity_type)
        || !PyObject_TypeCheck((PyObject *)r, Entity_type)
        )) Py_RETURN_NOTIMPLEMENTED;

    switch (op) {
        case Py_EQ: return PyBool_FromLong(Py_Is(l->world, r->world) && l->entity == r->entity);
        case Py_NE: return PyBool_FromLong(!Py_Is(l->world, r->world) || l->entity != r->entity);
        default: Py_RETURN_NOTIMPLEMENTED;
    }
}

static PyObject*
Entity_subscript(Entity_t *self, PyObject *key) {
    ecs_world_t *world = CHECK_TO_WORLD(self);

    if (!ecs_is_alive(world, self->entity))
        return PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );

    ecs_entity_t entity = 0;

    if (PyUnicode_Check(key)) {
        const char *name = PyUnicode_AsUTF8AndSize(key, NULL);
        if (!name)
            return NULL;

        entity = ecs_lookup_child(world, self->entity, name);
    } else {
        PyObject *iter = PyObject_GetIter(key);
        if (!iter)
            return PyErr_Format(PyExc_TypeError
                , "Expected str | iter[str], got %R"
                , key
                );

        entity = self->entity;

        PyObject *item;
        while ((item = PyIter_Next(iter))) {
            if (!PyUnicode_Check(item)) {
                Py_DECREF(item);
                Py_DECREF(iter);
                return NULL;
            }

            const char *name = PyUnicode_AsUTF8AndSize(item, NULL);
            if (!name) {
                Py_DECREF(item);
                Py_DECREF(iter);
                return NULL;
            }

            entity = ecs_lookup_child(world, entity, name);

            Py_DECREF(item);
            if (!entity) {
                PyErr_SetObject(PyExc_KeyError, key);
                return NULL;
            }
        }
        Py_DECREF(iter);
        if (PyErr_Occurred())
            return NULL;
    }

    if (entity)
        return (PyObject *)Entity_make(self->world, entity);

    PyErr_SetObject(PyExc_KeyError, key);
    return NULL;
}


#undef CHECK_TO_WORLD

static PyMethodDef Entity_methods[] = {
    { "clear", (PyCFunction)Entity_clear, METH_NOARGS },
    { "delete", (PyCFunction)Entity_delete, METH_NOARGS },
    { NULL },
};

static PyGetSetDef Entity_getset[] = {
    { "alias", (getter)Entity_G_alias, (setter)Entity_S_alias },
    { "alive", (getter)Entity_G_alive },
    { "enabled", (getter)Entity_G_enabled, (setter)Entity_S_enabled },
    { "exists", (getter)Entity_G_exists },
    { "id", (getter)Entity_G_id },
    { "name", (getter)Entity_G_name, (setter)Entity_S_name },
    { "parent", (getter)Entity_G_parent, (setter)Entity_S_parent },
    { "path", (getter)Entity_G_path },
    { "symbol", (getter)Entity_G_symbol, (setter)Entity_S_symbol },
    { "valid", (getter)Entity_G_valid },
    { "version", (getter)Entity_G_version, (setter)Entity_S_version },
    { NULL },
};

static /* const */ PySlot Entity_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Entity"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Entity_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Entity_dealloc),
    PySlot_FUNC(Py_tp_richcompare, (void (*)(void))Entity_richcompare),
    PySlot_FUNC(Py_mp_subscript, (void (*)(void))Entity_subscript),
    PySlot_STATIC_DATA(Py_tp_methods, Entity_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Entity_getset),
    PySlot_END,
};

bool
register_Entity(PyObject *module) {
    Entity_type = (PyTypeObject *)PyType_FromSlots(Entity_slots);
    return PyModule_AddObjectRef(module, "Entity", (PyObject *)Entity_type) >= 0;
}

/**/
