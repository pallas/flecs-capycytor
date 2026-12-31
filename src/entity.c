/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "entity.h"

#include <assert.h>

#include "iter.h"
#include "value.h"
#include "world.h"
#include "x-flecs.h"

PyTypeObject *Entity_type = NULL;

typedef struct Entity_t {
    PyObject_HEAD
    World_t *world;
    ecs_entity_t entity;
} Entity_t;

bool
World_has_Entity(World_t *world, Entity_t *entity) {
    return true
        && entity && PyObject_TypeCheck((PyObject *)entity, Entity_type)
        && Py_Is((PyObject *)world, (PyObject *)entity->world)
        && World_is_active(world)
        && ecs_is_alive(to_World(world, NULL), entity->entity)
        ;;
}

ecs_entity_t
to_Entity(World_t *world, Entity_t *self) {
    if (!self || !PyObject_TypeCheck((PyObject *)self, Entity_type)) {
        PyErr_Format(PyExc_TypeError
            , "Expected %N, got %R"
            , Entity_type
            , (PyObject *)self
            );
        return 0;
    }

    if (!world)
        return self->entity;

    if (!Py_Is((PyObject *)world, (PyObject *)self->world)) {
        PyErr_Format(PyExc_ValueError
            , "%R is in %R, not %R"
            , (PyObject *)self
            , self->world
            , (PyObject *)world
            );
        return 0;
    }

    return World_valid_entity(world, self->entity);
}

inline
static ecs_world_t *
Entity_to_World(Entity_t *self) {
    return to_World(self->world, (PyObject *)self);
}

inline
static ecs_world_t *
Entity_inhabits_World(Entity_t *self) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        return NULL;

    if (!ecs_is_alive(world, self->entity)) {
        PyErr_Format(PyExc_ReferenceError
            , "%R is not alive in %R"
            , (PyObject *)self
            , self->world
            );
        return NULL;
    }

    return world;
}

Entity_t*
Entity_make(World_t *world, ecs_entity_t entity) {
    Entity_t *self = (Entity_t *)PyType_GenericAlloc(Entity_type, 0);
    if (!self) {
        PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N in %R"
            , Entity_type
            , world
            );
        return NULL;
    }

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->entity = entity;

    return self;
}

static void
Entity_dealloc(Entity_t *self) {
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Py_CLEAR(self->world);
    release((PyObject *)self);
    Py_CLEAR(type);
}

static PyObject*
Entity_clear(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        return NULL;

    ecs_clear(world, self->entity);
    return Py_NewRef((PyObject *)self);
}

static PyObject*
Entity_delete(Entity_t *self, PyObject *unused) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        return NULL;

    ecs_delete(world, self->entity);
    Py_RETURN_NONE;
}

static PyObject*
Entity_G_id(Entity_t *self, void *closure) {
    return PyLong_FromUnsignedLongLong(ecs_strip_generation(self->entity));
}

static PyObject*
Entity_G_layout(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const ecs_type_info_t *type = ecs_get_type_info(world, self->entity);
    if (!type)
        Py_RETURN_NONE;

    return Py_BuildValue("(ii)", (int)type->size, (int)type->alignment);
}

static PyObject*
Entity_G_format(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const char *format = World_format_string(self->world, self->entity);
    return format ? PyUnicode_FromString(format) : Py_NewRef(Py_None);
}

static PyObject*
Entity_G_version(Entity_t *self, void *closure) {
    return PyLong_FromUnsignedLongLong(ecs_get_version(self->entity));
}

static PyObject*
Entity_G_valid(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        PyErr_Clear();

    return (PyBool_FromLong(true
        && world
        && ecs_is_valid(world, self->entity)
        ));
}

static PyObject*
Entity_G_alive(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        PyErr_Clear();

    return (PyBool_FromLong(true
        && world
        && ecs_is_alive(world, self->entity)
        ));
}

static PyObject*
Entity_G_exists(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_to_World(self);
    if (!world)
        PyErr_Clear();

    return (PyBool_FromLong(true
        && world
        && ecs_exists(world, self->entity)
        ));
}

static PyObject*
Entity_G_enabled(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    return (PyBool_FromLong(true
        && ecs_is_alive(world, self->entity)
        && !ecs_has_id(world, self->entity, EcsDisabled)
        ));
}

static int
Entity_S_enabled(Entity_t *self, PyObject *value, void *closure) {
    if (!value) {
        PyErr_Format(PyExc_TypeError
            , "Cannot delete `enabled` from %R in %R"
            , (PyObject *)self
            , self->world
            );
        return -1;
    }

    int enable = PyObject_IsTrue(value);
    if (enable < 0)
        return -1;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    ecs_enable(world, self->entity, enable);
    return 0;
}

static PyObject*
Entity_G_name(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const char *name = ecs_get_name(world, self->entity);
    if (name)
        return PyUnicode_FromString(name);

    Py_RETURN_NONE;
}

static int
Entity_S_name(Entity_t *self, PyObject *value, void *closure) {
    if (!World_mutable(self->world))
        return -1;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    if (!value || Py_IsNone(value)) {
        ecs_set_name(world, self->entity, NULL);
    } else {
        const char *name = fc_as_utf8(value);
        if (!name)
            return -1;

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
                , path ? path : name
                , self->world
                );
            ecs_os_free(path);
            return -1;
        }
    }

    return 0;
}

static PyObject*
Entity_G_alias(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const char *alias = x_ecs_get_alias(world, self->entity);
    if (alias)
        return PyUnicode_FromString(alias);

    Py_RETURN_NONE;
}

static int
Entity_S_alias(Entity_t *self, PyObject *value, void *closure) {
    if (!World_mutable(self->world))
        return -1;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    if (!value || Py_IsNone(value)) {
        ecs_set_alias(world, self->entity, NULL);
    } else {
        const char *alias = fc_as_utf8(value);
        if (!alias)
            return -1;

        ecs_entity_t entity = x_ecs_lookup_alias(world, alias);

        if (!entity) {
            ecs_set_alias(world, self->entity, alias);
        } else if (entity != self->entity) {
            char *path = ecs_get_path(world, entity);
            PyErr_Format(PyExc_ValueError
                , "Cannot set %R alias to %U, owned by .%s in %R"
                , self
                , value
                , path ? path : alias
                , self->world
                );
            ecs_os_free(path);
            return -1;
        }
    }

    return 0;
}

static PyObject*
Entity_G_parent(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_entity_t parent = ecs_get_parent(world, self->entity);
    if (parent)
        return (PyObject *)Entity_make(self->world, parent);

    Py_RETURN_NONE;
}

static bool
Entity_name_collision(ecs_world_t *world, ecs_entity_t entity, ecs_entity_t parent) {
    const char *name = ecs_get_name(world, entity);
    if (!name)
        return false;

    ecs_entity_t other = ecs_lookup_child(world, parent, name);
    if (!other || other == entity)
        return false;

    return true;
}

static int
Entity_S_parent(Entity_t *self, PyObject *value, void *closure) {
    if (!World_mutable(self->world))
        return -1;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    bool uses_parent = ecs_owns_id(world, self->entity, ecs_id(EcsParent));

    if (!value || Py_IsNone(value)) {
        if (Entity_name_collision(world, self->entity, 0)) {
            PyErr_Format(PyExc_ValueError
                , "Cannot reparent %R to root due to name collision"
                , (PyObject *)self
                );
            return -1;
        }

        if (uses_parent)
            ecs_remove(world, self->entity, EcsParent);
        else
            ecs_remove_pair(world, self->entity, EcsChildOf, EcsWildcard);

        return 0;
    } else {
        ecs_entity_t parent;
        switch (World_lookup_entity(self->world, value, &parent)) {
        case 0: fc_key_error(value); /* fallthrough */
        case -1: return -1;
        default: Py_UNREACHABLE();
        case 1: break;
        }
        if (!parent)
            parent = to_Entity(NULL, (Entity_t *)value);

        if (Entity_name_collision(world, self->entity, parent)) {
            ecs_strbuf_t buf = {0};
            ecs_get_path_buf(world, parent, &buf);
            PyErr_Format(PyExc_ValueError
                , "Cannot reparent %R to %.*s due to name collision"
                , (PyObject *)self
                , (int)buf.length, buf.content
                );
            ecs_strbuf_reset(&buf);
            return -1;
        }

        for (ecs_entity_t i = parent ; i ; i = ecs_get_parent(world, i))
            if (i == self->entity) {
                ecs_strbuf_t buf = {0};
                ecs_get_path_buf(world, parent, &buf);
                PyErr_Format(PyExc_ValueError
                    , "%R is an ancestor of %.*s"
                    , (PyObject *)self
                    , (int)buf.length, buf.content
                    );
                ecs_strbuf_reset(&buf);
                return -1;
            }

        if (uses_parent)
            ecs_set(world, self->entity, EcsParent, { .value = parent });
        else
            ecs_add_pair(world, self->entity, EcsChildOf, parent);

        return 0;
    }
}

static PyObject*
Entity_G_path(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_strbuf_t buf = {0};
    ecs_get_path_buf(world, self->entity, &buf);
    PyObject *object = PyUnicode_DecodeUTF8(buf.content, buf.length, NULL);
    ecs_strbuf_reset(&buf);
    return object;
}

static PyObject*
Entity_G_symbol(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const char *symbol = ecs_get_symbol(world, self->entity);
    if (symbol)
        return PyUnicode_FromString(symbol);

    Py_RETURN_NONE;
}

static int
Entity_S_symbol(Entity_t *self, PyObject *value, void *closure) {
    if (!World_mutable(self->world))
        return -1;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    if (!value || Py_IsNone(value)) {
        ecs_set_symbol(world, self->entity, NULL);
    } else {
        const char *symbol = fc_as_utf8(value);
        if (!symbol)
            return -1;

        ecs_entity_t entity = ecs_lookup_symbol(world, symbol, false, false);

        if (!entity) {
            ecs_set_symbol(world, self->entity, symbol);
        } else if (entity != self->entity) {
            char *path = ecs_get_path(world, entity);
            PyErr_Format(PyExc_ValueError
                , "Cannot set %R symbol to %U, owned by .%s in %R"
                , self
                , value
                , path ? path : symbol
                , self->world
                );
            ecs_os_free(path);
            return -1;
        }
    }

    return 0;
}

static PyObject *
Entity_G_type(Entity_t *self, void *closure) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    const ecs_type_t *type = ecs_get_type(world, self->entity);
    PyObject *object = PyFrozenSet_New(NULL);
    if (!type || !object)
        return object;

    for (int32_t i = 0; i < type->count; ++i) {
        PyObject *item = ID_make(self->world, type->array[i]);
        if (!item) {
            Py_DECREF(object);
            return NULL;
        } else if (PySet_Add(object, item)) {
            Py_DECREF(item);
            Py_DECREF(object);
            return NULL;
        } else {
            Py_DECREF(item);
        }
    }

    return object;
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

static int
Entity_lookup_entity(Entity_t *self, PyObject *key, ecs_entity_t *result) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return -1;

    if (PyObject_TypeCheck(key, Entity_type)) {
        Entity_t *entity = (Entity_t *)key;
        if (!World_has_Entity(self->world, entity))
            return 0;

        *result = 0;
        return ecs_get_parent(world, entity->entity) == self->entity;
    } else if (PyUnicode_Check(key)) {
        const char *name = fc_as_utf8(key);
        if (!name)
            return -1;

        *result = ecs_lookup_child(world, self->entity, name);
        return 0 != *result;
    } else {
        PyObject *iter = PyObject_GetIter(key);
        if (!iter) {
            PyErr_Format(PyExc_TypeError
                , "Expected str | iter[str], got %R"
                , key
                );
            return -1;
        }

        return fc_lookup_path_iter(world, self->entity, iter, result);
    }
}

static PyObject*
Entity_subscript(Entity_t *self, PyObject *key) {
    ecs_entity_t entity;
    switch (Entity_lookup_entity(self, key, &entity)) {
    case 1:
        return entity
            ? (PyObject *)Entity_make(self->world, entity)
            : Py_NewRef(key);
            ;

    case 0: return fc_key_error(key);
    case -1: return NULL;

    default: Py_UNREACHABLE();
    }
}

static int
Entity_contains(Entity_t *self, PyObject *key) {
    ecs_entity_t entity;
    return Entity_lookup_entity(self, key, &entity);
}

static PyObject *
Entity_iter(Entity_t *self) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_iter_t iter = ecs_children(world, self->entity);
    return (PyObject *)Iter_make(self->world, (PyObject *)self, iter);
}

static Py_hash_t
Entity_hash(Entity_t *self) {
    Py_hash_t hash = PyObject_Hash((PyObject *)self->world);
    if (hash == -1)
        return -1;

    hash ^= (Py_uhash_t)self->entity;
    return hash != -1 ? hash : -2;
}

static PyObject*
Entity_repr(Entity_t *self) {
    ecs_world_t *world = World_is_active(self->world)
        ? to_World(self->world, NULL)
        : NULL
        ;
    const char *status
        = !world ? "defunct"
        : ecs_is_alive(world, self->entity) ? "alive"
        : "dead"
        ;
    char *str = world
        ? ecs_entity_str(world, self->entity)
        : NULL
        ;

    if (!str)
        return PyUnicode_FromFormat("<%T #%llu @ %llu (%s)>"
            , (PyObject *)self
            , (unsigned long long)ecs_strip_generation(self->entity)
            , (unsigned long long)ecs_get_version(self->entity)
            , status
            );

    PyObject *result = PyUnicode_FromFormat("<%T %s (%s)>"
        , (PyObject *)self
        , str
        , status
        );
    ecs_os_free(str);
    return result;
}

static PyObject*
Entity_str(Entity_t *self) {
    ecs_world_t *world = World_is_active(self->world)
        ? to_World(self->world, NULL)
        : NULL
        ;

    if (!world)
        return PyUnicode_FromFormat("<%T #%llu @ %llu (defunct)>"
            , (PyObject *)self
            , (unsigned long long)ecs_strip_generation(self->entity)
            , (unsigned long long)ecs_get_version(self->entity)
            );

    if (!ecs_is_alive(world, self->entity))
        return PyUnicode_FromFormat("<%T #%llu @ %llu (dead)>"
            , (PyObject *)self
            , (unsigned long long)ecs_strip_generation(self->entity)
            , (unsigned long long)ecs_get_version(self->entity)
            );

    const char *symbol = ecs_get_symbol(world, self->entity);
    if (symbol && *symbol)
        return PyUnicode_FromString(symbol);

    const char *alias = x_ecs_get_alias(world, self->entity);
    if (alias && *alias)
        return PyUnicode_FromString(alias);

    ecs_strbuf_t buf = {0};
    ecs_get_path_buf(world, self->entity, &buf);
    PyObject *object = PyUnicode_DecodeUTF8(buf.content, buf.length, NULL);
    ecs_strbuf_reset(&buf);
    return object;
}

static PyObject *
Entity_add(Entity_t *self, PyObject *value) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_id_t id = to_ID(self->world, value);
    if (!id)
        return NULL;

    if (!ecs_id_is_valid(world, id))
        return PyErr_Format(PyExc_ValueError
            , "Invalid ID %R"
            , value
            );

    ecs_add_id(world, self->entity, id);
    Py_RETURN_NONE;
}

static PyObject *
Entity_sub(Entity_t *self, PyObject *value) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_id_t id = to_ID(self->world, value);
    if (!id)
        return NULL;

    ecs_remove_id(world, self->entity, id);
    Py_RETURN_NONE;
}

static PyObject *
Entity_has(Entity_t *self, PyObject *value) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_id_t id = to_ID(self->world, value);
    if (!id) {
        if (!PyErr_ExceptionMatches(PyExc_ReferenceError))
            return NULL;
        PyErr_Clear();
        Py_RETURN_FALSE;
    }

    return PyBool_FromLong(ecs_has_id(world, self->entity, id));
}

static PyObject *
Entity_own(Entity_t *self, PyObject *value) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_id_t id = to_ID(self->world, value);
    if (!id) {
        if (!PyErr_ExceptionMatches(PyExc_ReferenceError))
            return NULL;
        PyErr_Clear();
        Py_RETURN_FALSE;
    }

    return PyBool_FromLong(ecs_owns_id(world, self->entity, id));
}

static PyObject *
Entity_get(Entity_t *self, PyObject *component) {
    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_id_t id = to_ID(self->world, component);
    if (!id)
        return NULL;

    if (!ecs_id_is_valid(world, id))
        return PyErr_Format(PyExc_ValueError
            , "Invalid ID %R"
            , component
            );

    const ecs_type_info_t *type_info = ecs_get_type_info(world, id);
    if (!type_info)
        return PyErr_Format(PyExc_TypeError
            , "Component %R has no storage"
            , component
            );

    const void *data = ecs_get_id(world, self->entity, id);
    if (data)
        return PyBytes_FromStringAndSize(data, type_info->size);

    Py_RETURN_NONE;
}

static PyObject *
Entity_set(Entity_t *self, PyObject *args) {
    PyObject *component;
    Py_buffer view;
    if (!PyArg_ParseTuple(args, "Oy*|:set", &component, &view))
        return NULL;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        goto bail;


    ecs_id_t id = to_ID(self->world, component);
    if (!id)
        goto bail;

    if (!ecs_id_is_valid(world, id)) {
        PyErr_Format(PyExc_ValueError
            , "Invalid ID %R"
            , component
            );
        goto bail;
    }

    const ecs_type_info_t *type_info = ecs_get_type_info(world, id);
    if (!type_info) {
        PyErr_Format(PyExc_TypeError
            , "Component %R has no storage"
            , component
            );
        goto bail;
    }

    if (view.len != type_info->size) {
        PyErr_Format(PyExc_ValueError
            , "Expected %llu bytes, got %llu"
            , (unsigned long long)type_info->size
            , (unsigned long long)view.len
            );
        goto bail;
    }

    ecs_set_id(world, self->entity, id, view.len, view.buf);
    PyBuffer_Release(&view);
    Py_RETURN_NONE;

bail:
    PyBuffer_Release(&view);
    return NULL;
}

static PyObject *
Entity_value(Entity_t *self, PyObject *arg) {
    uint32_t value;
    if (PyLong_AsUInt32(arg, &value) < 0)
        return NULL;

    ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    return (PyObject *)Value_make(self, value);
}

static PyObject *
Entity_values(Entity_t *self, PyObject *value) {
    const ecs_world_t *world = Entity_inhabits_World(self);
    if (!world)
        return NULL;

    ecs_entity_t relation;
    switch (World_lookup_entity(self->world, value, &relation)) {
    case 0: return fc_key_error(value);
    case -1: return NULL;
    default: Py_UNREACHABLE();
    case 1: break;
    }

    if (!relation)
        relation = to_Entity(self->world, (Entity_t *)value);

    world = ecs_get_world(world);

    const ecs_table_t *table = ecs_get_table(world, self->entity);
    PyObject *object = PyFrozenSet_New(NULL);
    if (!table || !object)
        return object;

    const ecs_id_t pattern = ecs_pair(relation, EcsWildcard);

    ecs_id_t id;
    int32_t index = -1;
    while ((index = ecs_search_offset(world, table, index+1, pattern, &id)) >= 0) {
        if (!ECS_IS_VALUE_PAIR(id))
            continue;

        PyObject *item = PyLong_FromUInt32(ECS_PAIR_SECOND(id));
        if (!item) {
            Py_DECREF(object);
            return NULL;
        } else if (PySet_Add(object, item)) {
            Py_DECREF(item);
            Py_DECREF(object);
            return NULL;
        } else {
            Py_DECREF(item);
        }
    }

    return object;
}

static PyMethodDef Entity_methods[] = {
    { "add", (PyCFunction)Entity_add, METH_O },
    { "clear", (PyCFunction)Entity_clear, METH_NOARGS },
    { "delete", (PyCFunction)Entity_delete, METH_NOARGS },
    { "get", (PyCFunction)Entity_get, METH_O },
    { "has", (PyCFunction)Entity_has, METH_O },
    { "own", (PyCFunction)Entity_own, METH_O },
    { "set", (PyCFunction)Entity_set, METH_VARARGS },
    { "sub", (PyCFunction)Entity_sub, METH_O },
    { "value", (PyCFunction)Entity_value, METH_O },
    { "values", (PyCFunction)Entity_values, METH_O },
    { NULL },
};

static PyGetSetDef Entity_getset[] = {
    { "alias", (getter)Entity_G_alias, (setter)Entity_S_alias },
    { "alive", (getter)Entity_G_alive },
    { "enabled", (getter)Entity_G_enabled, (setter)Entity_S_enabled },
    { "exists", (getter)Entity_G_exists },
    { "format", (getter)Entity_G_format },
    { "id", (getter)Entity_G_id },
    { "layout", (getter)Entity_G_layout },
    { "name", (getter)Entity_G_name, (setter)Entity_S_name },
    { "parent", (getter)Entity_G_parent, (setter)Entity_S_parent },
    { "path", (getter)Entity_G_path },
    { "symbol", (getter)Entity_G_symbol, (setter)Entity_S_symbol },
    { "type", (getter)Entity_G_type },
    { "valid", (getter)Entity_G_valid },
    { "version", (getter)Entity_G_version },
    { NULL },
};

static /* const */ PySlot Entity_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Entity"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS entity"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Entity_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Entity_dealloc),
    PySlot_FUNC(Py_mp_subscript, (void (*)(void))Entity_subscript),
    PySlot_FUNC(Py_sq_contains, (void (*)(void))Entity_contains),
    PySlot_FUNC(Py_tp_hash, (void (*)(void))Entity_hash),
    PySlot_FUNC(Py_tp_iter, (void (*)(void))Entity_iter),
    PySlot_FUNC(Py_tp_repr, (void (*)(void))Entity_repr),
    PySlot_FUNC(Py_tp_richcompare, (void (*)(void))Entity_richcompare),
    PySlot_FUNC(Py_tp_str, (void (*)(void))Entity_str),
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
