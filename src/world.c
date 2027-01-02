/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "world.h"

#include <assert.h>
#include <inttypes.h>

#include "context.h"
#include "entity.h"
#include "iter.h"
#include "pair.h"
#include "query.h"
#include "value.h"
#include "x-flecs.h"

PyTypeObject *World_type = NULL;

typedef struct World_t {
    PyObject_HEAD
    ecs_world_t *world;
    int32_t pins;

    ecs_entity_t module;
    ecs_entity_t format, format_string;
    ecs_entity_t prefer_childof;
} World_t;

ecs_world_t *
to_World(World_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));
    return self->pins
        ? ecs_get_stage(self->world, 0)
        : self->world
        ;
}

bool
World_get_pair(World_t *self, ecs_id_t id, ecs_entity_t *first, ecs_entity_t *second) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (!ecs_id_is_pair(id)) {
        PyErr_Format(PyExc_ValueError
            , "Non-pair ID %llu"
            , (unsigned long long)id
            );
        return false;
    }

    bool literal = ECS_IS_VALUE_PAIR(id);

    *first = ecs_pair_first(self->world, id);
    *second = literal
        ? ECS_PAIR_SECOND(id)
        : ecs_pair_second(self->world, id)
        ;

    if (*first && (literal || *second))
        return true;

    PyErr_Format(PyExc_ReferenceError
        , "ID %llu is not valid in %R"
        , (unsigned long long)id
        , (PyObject *)self
        );
    return false;
}

const char *
World_format_string(const World_t *self, ecs_id_t id) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    ecs_entity_t entity = ecs_get_typeid(self->world, id);
    if (!entity)
        return NULL;

    const ecs_string_t *value = ecs_get_id(
        self->world,
        entity,
        self->format_string
    );

    return value ? *value : NULL;
}

bool
World_prefer_childof(const World_t *self, ecs_entity_t entity) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));
    return ecs_owns_id(self->world, entity, self->prefer_childof);
}

ecs_id_t
World_valid_id(World_t *self, ecs_id_t id) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if ((id
        && ecs_id_is_pair(id)
        && ecs_pair_first(self->world, id)
        && ((ECS_IS_VALUE_PAIR(id)
            || ecs_pair_second(self->world, id)
            ))
        )) return id;
    else if ((id
        && !ecs_id_is_pair(id)
        && ecs_is_valid(self->world, id)
        )) return id;

    PyErr_Format(PyExc_ValueError
        , "ID %llu is not valid in %R"
        , (unsigned long long)id
        , (PyObject *)self
        );
    return 0;
}

ecs_id_t
World_id_by_name(World_t *self, PyObject *value) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    const char *name = fc_as_utf8(value);
    if (!name)
        return 0;

    ecs_id_t id = x_ecs_id_from_str(self->world, name);
    if (id)
        return id;

    PyErr_Format(PyExc_ValueError
        , "%R is not valid in %R"
        , value
        , (PyObject *)self
        );
    return 0;
}

ecs_entity_t
World_valid_entity(World_t *self, ecs_entity_t entity) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    static const ecs_entity_t flags_mask = ~(ECS_ENTITY_MASK | ECS_GENERATION_MASK);
    if (!entity || (entity & flags_mask)) {
        PyErr_Format(PyExc_ValueError
            , "ID %llu is not valid in %R"
            , (unsigned long long)entity
            , (PyObject *)self
            );
    }

    if (ecs_is_valid(self->world, entity))
        return entity;

    PyErr_Format(PyExc_ReferenceError
        , "ID %llu is not alive in %R"
        , (unsigned long long)entity
        , (PyObject *)self
        );
    return 0;
}

ecs_entity_t
World_entity_by_name(World_t *self, PyObject *value) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    const char *name = fc_as_utf8(value);
    if (!name)
        return 0;

    ecs_id_t id = ecs_lookup(self->world, name);
    if (!id) {
        PyErr_Format(PyExc_ValueError
            , "Invalid ID %R"
            , value
            );
        return 0;
    }

    if (ecs_is_alive(self->world, id))
        return id;

    PyErr_Format(PyExc_ReferenceError
        , "%R is not alive in %R"
        , value
        , (PyObject *)self
        );
    return 0;
}

ecs_entity_t
World_entity_by_index(World_t *self, PyObject *value) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    uint32_t id;
    if (PyLong_AsUInt32(value, &id))
        return 0;

    ecs_entity_t entity = ecs_get_alive(self->world, id);
    if (entity)
        return entity;

    PyErr_Format(PyExc_ReferenceError
        , "%R is not alive in %R"
        , value
        , (PyObject *)self
        );
    return 0;
}

static ecs_id_t
World_id_basic(World_t *self, PyObject *value) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (PyObject_TypeCheck(value, Entity_type)) {
        return to_Entity(self, (Entity_t *)value);
    } else if (Py_IsNone(value)) {
        return EcsAny;
    } else if (Py_Is(value, Py_Ellipsis)) {
        return EcsWildcard;
    } else if (PyUnicode_Check(value)) {
        return World_id_by_name(self, value);
    } else if (PyIndex_Check(value)) {
        return World_entity_by_index(self, value);
    }

    PyErr_Format(PyExc_TypeError
        , "Expected %N | str | int | ... | None, got %R"
        , Entity_type
        , value
        );
    return 0;
}

ecs_id_t
to_ID(World_t *self, PyObject *value) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (PyObject_TypeCheck(value, Value_type))
        return to_Value(self, (Value_t*)value);

    if (PyObject_TypeCheck(value, Pair_type))
        return to_Pair(self, (Pair_t*)value);

    if (!PyTuple_Check(value))
        return World_id_basic(self, value);

    Py_ssize_t len = PyTuple_Size(value);
    if (len < 0)
        return 0;

    if (len != 2)
        goto bail;

    PyObject *relation = PyTuple_GetItem(value, 0);
    if (!relation)
        return 0;

    ecs_id_t r = PyUnicode_Check(relation)
        ? World_entity_by_name(self, relation)
        : World_id_basic(self, relation)
        ;
    if (!r)
        return 0;

    PyObject *target = PyTuple_GetItem(value, 1);
    if (!target)
        return 0;

    ecs_id_t t = World_id_basic(self, target);
    if (!t)
        return 0;

    if (ecs_is_valid(self->world, r) && ecs_is_valid(self->world, t))
        return ecs_pair(r, t);

bail:
    PyErr_Format(PyExc_ValueError
        , "Expected tuple[relation, target], got %R"
        , value
        );
    return 0;
}

PyObject *
ID_make(World_t *self, ecs_id_t id) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (!ecs_id_is_pair(id)) {
        if (id & ECS_ID_FLAGS_MASK)
            return PyErr_Format(PyExc_NotImplementedError
                , "Unsupported ID flags %llu"
                , (unsigned long long)id
                );

        return (PyObject *)Entity_make(self, id);
    }

    ecs_entity_t first, second;
    if (!World_get_pair(self, id, &first, &second))
        return NULL;

    Entity_t *relation = Entity_make(self, first);
    if (!relation)
        return NULL;

    if (ECS_IS_VALUE_PAIR(id)) {
        Value_t *value = Value_make(relation, (uint32_t)second);
        Py_DECREF((PyObject *)relation);
        return (PyObject *)value;
    }

    Entity_t *target = Entity_make(self, second);
    if (!target) {
        Py_DECREF(relation);
        return NULL;
    }

    Pair_t *pair = Pair_make(relation, target);
    Py_DECREF(relation);
    Py_DECREF(target);
    return (PyObject *)pair;
}

static void
World_add_PreferChildOf(ecs_iter_t *it) {
    const EcsParent *parents = ecs_table_get(
        it->world,
        it->table,
        EcsParent,
        it->offset
    );
    if (!parents)
        return;

    for (int32_t i = 0 ; i < it->count ; ++i) {
        ecs_entity_t entity = it->entities[i];
        ecs_entity_t parent = parents[i].value;
        if (parent)
            ecs_add_pair(it->stage, entity, EcsChildOf, parents[i].value);
    }
}

static void
World_remove_PreferChildOf(ecs_iter_t *it) {
    if (ecs_world_get_flags(it->world) & EcsWorldFini)
        return;

    ecs_table_t *next = it->other_table;
    if (!next)
        return;

    ecs_entity_t parent = ecs_table_get_target(it->world, next, EcsChildOf, 0);
    if (!parent)
        return;

    for (int32_t i = 0; i < it->count; ++i) {
        ecs_entity_t entity = it->entities[i];
        ecs_set(it->stage, entity, EcsParent, { .value = parent });
    }
}

static PyObject*
World_new(PyTypeObject *type, PyObject *args, PyObject *kwargs) {
    World_t *self = (World_t *)PyType_GenericAlloc(World_type, 0);
    if (!self)
        return NULL;

    self->pins = 0;
    self->world = ecs_mini();
    if (!self->world)
        goto bail;

    ecs_entity_t meta = ECS_IMPORT(self->world, FlecsMeta);
    if (!meta)
        goto bail;

    self->module = ecs_entity(self->world, {
        .name = "capycytor"
    });
    if (!self->module)
        goto bail;

    self->format = ecs_entity(self->world, {
        .name = "Format",
        .parent = self->module
    });
    if (!self->format)
        goto bail;

    self->format_string = ecs_pair(self->format, ecs_id(ecs_string_t));

    self->prefer_childof = ecs_entity(self->world, {
        .name = "PreferChildOf",
        .parent = self->module
    });
    if (!self->prefer_childof)
        goto bail;

    ecs_observer(self->world, {
        .query.terms = {{
            .id = self->prefer_childof,
            .src.id = EcsSelf,
        }},
        .events = { EcsOnAdd },
        .callback = World_add_PreferChildOf,
    });

    ecs_observer(self->world, {
        .query.terms = {{
            .id = self->prefer_childof,
            .src.id = EcsSelf,
        }},
        .events = { EcsOnRemove },
        .callback = World_remove_PreferChildOf,
    });

    return (PyObject *)self;

bail:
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

inline
static bool
Parse_layout(PyObject *value, uint32_t *size, uint32_t *alignment, const char * format[]) {
    if (PyUnicode_Check(value)) {
        *format = fc_as_utf8(value);
        if (!*format)
            return false;

        Py_ssize_t result = PyBuffer_SizeFromFormat(*format);
        if (result < 0)
            return false;

        *size = result;
        *alignment = !!*size;
    } else if (!PyTuple_Check(value) || PyTuple_Size(value) != 2) {
            PyErr_Format(PyExc_TypeError
                , "Expected str | tuple[int|str, int], got %R"
                , value
                );
            return false;
    } else {
        PyObject *first = PyTuple_GetItem(value, 0);
        if (PyUnicode_Check(first)) {
            *format = fc_as_utf8(first);
            if (!*format)
                return false;

            Py_ssize_t result = PyBuffer_SizeFromFormat(*format);
            if (result < 0)
                return false;

            if (PyLong_AsUInt32(PyTuple_GetItem(value, 1), alignment) < 0)
                return false;

            *size = result;
        } else if (fc_unpack_uint32s(value, size, alignment)) {
            return NULL;
        } else {
            *format = NULL;
        }
    }

    if (!*size && !*alignment) /* this is fine ☕🔥🏠 */
        return true;

    if (*size > INT32_MAX && *alignment > INT32_MAX) {
        PyErr_Format(PyExc_OverflowError
            , "(size=%llu, alignment=%llu) exceeds ecs_size_t"
            , (unsigned long long)*size
            , (unsigned long long)*alignment
            );
        return false;
    } else if (*size > INT32_MAX) {
        PyErr_Format(PyExc_OverflowError
            , "size=%llu exceeds ecs_size_t"
            , (unsigned long long)*size
            );
        return false;
    } else if (*alignment > INT32_MAX) {
        PyErr_Format(PyExc_OverflowError
            , "alignment=%llu exceeds ecs_size_t"
            , (unsigned long long)*alignment
            );
        return false;
    } else if (!*size) {
        PyErr_Format(PyExc_ValueError
            , "alignment given without size"
            );
        return false;
    } else if (!*alignment) {
        PyErr_Format(PyExc_ValueError
            , "size given without alignment"
            );
        return false;
    } else if ((*alignment & (*alignment - 1))) {
        PyErr_Format(PyExc_ValueError
            , "Expected power-of-2 alignment, got %llu"
            , (unsigned long long)*alignment
            );
        return false;
    } else if (*alignment > ALIGNOF_MAX_ALIGN_T) {
        PyErr_Format(PyExc_ValueError
            , "size=%llu not a multiple of alignment=%llu"
            , (unsigned long long)*size
            , (unsigned long long)*alignment
        );
        return false;
    } else if (*size % *alignment) {
        PyErr_Format(PyExc_ValueError
            , "size=%llu not a multiple of alignment=%llu"
            , (unsigned long long)*size
            , (unsigned long long)*alignment
            );
        return false;
    }

    return true;
}

static PyObject*
World_entity(World_t *self, PyObject *args, PyObject *kwargs) {
    if (!World_mutable(self))
        return NULL;

    static char *const keywords[] = {
        "name",
        "id",
        "parent",
        "childof",
        "components",
        "bases",
        "alias",
        "symbol",
        "enabled",
        "layout",
        NULL
    };

    struct opts {
        PyObject *name;
        PyObject *id;
        PyObject *parent;
        PyObject *childof;
        PyObject *components;
        PyObject *bases;
        PyObject *alias;
        PyObject *symbol;
        PyObject *enabled;
        PyObject *layout;
    } opts = { NULL };

    if (!PyArg_ParseTupleAndKeywords(
        args, kwargs, "|O$OOOOOOOOO:entity", keywords
        , &opts.name
        , &opts.id
        , &opts.parent
        , &opts.childof
        , &opts.components
        , &opts.bases
        , &opts.alias
        , &opts.symbol
        , &opts.enabled
        , &opts.layout
    )) return NULL;

    bool low_id = false;
    ecs_entity_t entity = 0;
    if (opts.id && PyUnicode_Check(opts.id)) {
        int do_low = PyUnicode_EqualToUTF8(opts.id, "low");
        if (do_low < 0)
            return NULL;
        else if (!do_low)
            return PyErr_Format(PyExc_ValueError
                , "Invalid %N ID mode %R"
                , Entity_type
                , opts.id
                );

        low_id = true;
    } else if (opts.id && PyTuple_Check(opts.id)) {
        uint32_t id, version;
        if (fc_unpack_uint32s(opts.id, &id, &version))
            return NULL;

        assert(id == ecs_strip_generation(id));
        if (!id)
            return PyErr_Format(PyExc_ValueError
                , "Invalid %N id %" PRIu32 " in %R"
                , Entity_type
                , id
                , opts.id
                );

        if (ecs_get_alive(self->world, id))
            return PyErr_Format(PyExc_ValueError
                , "%N #%S already alive in %R"
                , Entity_type
                , opts.id
                , (PyObject *)self
                );

        if (version > (ECS_GENERATION_MASK >> 32))
            return PyErr_Format(PyExc_ValueError
                , "Invalid %N id %" PRIu32 " in %R"
                , Entity_type
                , version
                , opts.id
                );

        entity = ECS_GENERATION_SET(id, version);
    } else if (opts.id && !Py_IsNone(opts.id)) {
        uint32_t id;
        if (PyLong_AsUInt32(opts.id, &id))
            return NULL;

        if (!id)
            return PyErr_Format(PyExc_ValueError
                , "Invalid %N ID %R"
                , Entity_type
                , opts.id
                );

        assert(id == ecs_strip_generation(id));
        if (ecs_get_alive(self->world, id))
            return PyErr_Format(PyExc_ValueError
                , "%N #%S already alive in %R"
                , Entity_type
                , opts.id
                , (PyObject *)self
                );

        entity = x_ecs_get_any(self->world, id);
        if (!entity)
            entity = id;
    }

    ecs_entity_t parent = 0;
    if (opts.parent && opts.childof) {
        return PyErr_Format(PyExc_TypeError
            , "mutually exclusive parent=%R & childof=%R both present"
            , opts.parent
            , opts.childof
            );
    } else if (opts.parent && !Py_IsNone(opts.parent)) {
        switch (World_lookup_entity(self, opts.parent, &parent)) {
        case 0: return fc_key_error(opts.parent);
        case -1: return NULL;
        default: Py_UNREACHABLE();
        case 1: break;
        }
        if (!parent)
            parent = to_Entity(NULL, (Entity_t *)opts.parent);
    } else if (opts.childof && !Py_IsNone(opts.childof)) {
        switch (World_lookup_entity(self, opts.childof, &parent)) {
        case 0: return fc_key_error(opts.childof);
        case -1: return NULL;
        default: Py_UNREACHABLE();
        case 1: break;
        }
        if (!parent)
            parent = to_Entity(NULL, (Entity_t *)opts.childof);
    } else if (!opts.parent && !opts.childof) {
        parent = ecs_get_scope(self->world);
    }

    const char * name = NULL;
    if (opts.name && !Py_IsNone(opts.name)) {
        name = fc_as_utf8(opts.name);
        if (!name)
            return NULL;

        ecs_entity_t other = ecs_lookup_child(self->world, parent, name);
        if (other) {
            char *path = ecs_get_path(self->world, other);
            PyErr_Format(PyExc_ValueError
                , "Cannot create %N %R, name collision with %s in %R"
                , Entity_type
                , opts.name
                , path ? path : name
                , (PyObject *)self
                );
            ecs_os_free(path);

            return NULL;
        }
    }

    const char * alias = NULL;
    if (opts.alias && !Py_IsNone(opts.alias)) {
        alias = fc_as_utf8(opts.alias);
        if (!alias)
            return NULL;

        ecs_entity_t other = x_ecs_lookup_alias(self->world, alias);
        if (other) {
            char *path = ecs_get_path(self->world, other);
            PyErr_Format(PyExc_ValueError
                , "Cannot create %N %R, alias collision with %s in %R"
                , Entity_type
                , opts.alias
                , path ? path : alias
                , (PyObject *)self
                );
            ecs_os_free(path);

            return NULL;
        }
    }

    const char * symbol = NULL;
    if (opts.symbol && !Py_IsNone(opts.symbol)) {
        symbol = fc_as_utf8(opts.symbol);
        if (!symbol)
            return NULL;

        ecs_entity_t other = ecs_lookup_symbol(self->world, symbol, false, false);
        if (other) {
            char *path = ecs_get_path(self->world, other);
            PyErr_Format(PyExc_ValueError
                , "Cannot create %N %R, symbol collision with %s in %R"
                , Entity_type
                , opts.symbol
                , path ? path : symbol
                , (PyObject *)self
                );
            ecs_os_free(path);

            return NULL;
        }
    }

    bool enabled = true;
    if (opts.enabled) {
        int value = PyObject_IsTrue(opts.enabled);
        if (value < 0)
            return NULL;
        enabled = value;
    }

    uint32_t size = 0;
    uint32_t alignment = 0;
    const char *format = NULL;
    if (opts.layout && !Parse_layout(opts.layout, &size, &alignment, &format))
            return NULL;

    if (opts.layout && !opts.id)
        low_id = true;

    if (entity) {
        ecs_make_alive(self->world, entity);
        if (!ecs_is_alive(self->world, entity))
            return PyErr_Format(PyExc_RuntimeError
                , "Failed to initialize %N #%S in %R"
                , Entity_type
                , opts.id
                , (PyObject *)self
                );
    } else {
        entity = low_id ? ecs_new_low_id(self->world) : ecs_new(self->world);
    }

    if (!entity)
        return PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N in %R"
            , Entity_type
            , (PyObject *)self
            );

    if (!enabled)
        ecs_enable(self->world, entity, false);

    if (opts.childof) /* childof explicitly requested, even if None */
        ecs_add_id(self->world, entity, self->prefer_childof);
    else if (parent && !opts.parent) /* childof not requested, but scope */
        ecs_add_id(self->world, entity, self->prefer_childof);

    if (parent && opts.parent) /* parent explicitly requested */
        ecs_set(self->world, entity, EcsParent, { .value = parent });
    else if (parent && !opts.parent) /* childof requested or scope */
        ecs_add_pair(self->world, entity, EcsChildOf, parent);

    if (name)
        ecs_set_name(self->world, entity, name);

    if (alias)
        ecs_set_alias(self->world, entity, alias);

    if (symbol)
        ecs_set_symbol(self->world, entity, symbol);

    PyObject *iter = NULL;

    if (opts.components) {
        iter = PyObject_GetIter(opts.components);
        if (!iter)
            goto bail;

        PyObject *item;
        while ((item = PyIter_Next(iter))) {
            ecs_id_t id = to_ID(self, item);
            Py_DECREF(item);
            if (!id)
                goto bail;

            if (!ecs_id_is_valid(self->world, id)) {
                PyErr_Format(PyExc_ValueError
                    , "ID %llu is not valid in %R"
                    , (unsigned long long)id
                    , (PyObject *)self
                    );
                goto bail;
            }

            if (!World_valid_entity(self, entity))
                goto bail;

            ecs_add_id(self->world, entity, id);
        }

        if (PyErr_Occurred() || !World_valid_entity(self, entity))
            goto bail;

        Py_CLEAR(iter);
    }

    if (opts.bases) {
        iter = PyObject_GetIter(opts.bases);
        if (!iter)
            goto bail;

        PyObject *item;
        while ((item = PyIter_Next(iter))) {
            ecs_entity_t base;
            int result = World_lookup_entity(self, item, &base);

            Py_DECREF(item);

            switch (result) {
            case 0: fc_key_error(item); /* fallthrough */
            case -1: goto bail;
            default: Py_UNREACHABLE();
            case 1: break;
            }

            if (!base)
                base = to_Entity(NULL, (Entity_t *)item);

            ecs_add_pair(self->world, entity, EcsIsA, base);
        }

        Py_CLEAR(iter);
    }

    if (opts.layout && size && alignment) {
        ecs_component_desc_t desc = {
            .entity = entity,
            .type = {
                .size = (ecs_size_t)size,
                .alignment = (ecs_size_t)alignment,
            },
        };
        if (!ecs_component_init(self->world, &desc)) {
            PyErr_Format(PyExc_RuntimeError
                , "Failed to initialize %N in %R"
                , Entity_type
                , self
                );
            goto bail;
        }

        if (format)
            ecs_set_id(self->world
                , entity
                , self->format_string
                , sizeof(format)
                , &format
                );
    }

    Entity_t *object = Entity_make(self, entity);
    if (object)
        return (PyObject *)object;

bail:
    Py_CLEAR(iter);
    ecs_delete(self->world, entity);
    return NULL;
}

static PyObject*
World_G_scope(World_t *self, void *unused) {
    ecs_entity_t entity = ecs_get_scope(self->world);

    if (entity)
        return (PyObject *)Entity_make(self, entity);

    Py_RETURN_NONE;
}

static int
World_S_scope(World_t *self, Entity_t *value, void *unused) {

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
        const char *expr = fc_as_utf8(arg);
        if (!expr)
            return NULL;

        ecs_query_t *query = ecs_query_init(ecs_get_stage(self->world, 0), &(ecs_query_desc_t){
                .expr = expr,
                .cache_kind = World_pinned(self) ? EcsQueryCacheNone : EcsQueryCacheDefault,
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

int
World_lookup_entity(World_t *self, PyObject *key, ecs_entity_t *result) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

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
        const char *name = fc_as_utf8(key);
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

    case 0: return fc_key_error(key);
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

static PyObject *
World_each(World_t *self, PyObject *value) {
    ecs_id_t id = to_ID(self, value);
    if (!id)
        return NULL;

    ecs_iter_t iter = ecs_each_id(self->world, id);
    return (PyObject *)Iter_make(self, (PyObject *)self, iter);
}

void
World_pin(World_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (1==ecs_os_ainc(&self->pins))
        ecs_readonly_begin(self->world, false);
}

void
World_unpin(World_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    assert(World_pinned(self));
    if (!ecs_os_adec(&self->pins))
        ecs_readonly_end(self->world);
}

bool
World_pinned(World_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    return !!self->pins;
}

bool
World_mutable(World_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, World_type));

    if (!self->pins)
        return true;

    PyErr_Format(PyExc_BufferError
        , "%R is read-only with %llu pins"
        , self
        , (unsigned long long)self->pins
        );

    return false;
}

static PyObject *
World_readonly_enter(World_t *self, PyObject *unused) {
    World_pin(self);
    Py_RETURN_NONE;
}

static PyObject *
World_readonly_exit(World_t *self, PyObject *unused) {
    World_unpin(self);
    Py_RETURN_NONE;
}

static PyObject *
World_readonly(World_t *self, PyObject *unused) {
    return Context_make((PyObject *)self, NULL
        , (PyCFunction)World_readonly_enter
        , (PyCFunction)World_readonly_exit
        );
}

static PyObject *
World_remove_all(World_t *self, PyObject *value) {
    ecs_id_t id = to_ID(self, value);
    if (!id)
        return NULL;

    ecs_world_t *world = self->pins
        ? ecs_get_stage(self->world, 0)
        : self->world
        ;
    ecs_remove_all(world, id);
    Py_RETURN_NONE;
}

static PyObject *
World_delete_with(World_t *self, PyObject *value) {
    ecs_id_t id = to_ID(self, value);
    if (!id)
        return NULL;

    ecs_world_t *world = self->pins
        ? ecs_get_stage(self->world, 0)
        : self->world
        ;
    ecs_delete_with(world, id);
    Py_RETURN_NONE;
}

static PyObject *
World_tags(World_t *self, PyObject *args) {
    Py_ssize_t count = PyTuple_Size(args);

    for (Py_ssize_t i = 0; i < count; i++) {
        PyObject *item = PyTuple_GetItem(args, i);
        if (!item || !fc_as_utf8(item))
            return NULL;
    }

    ecs_world_t *world = self->pins
        ? ecs_get_stage(self->world, 0)
        : self->world
        ;

    PyObject *tuple = PyTuple_New(count);
    if (!tuple)
        return NULL;

    for (Py_ssize_t i = 0; i < count; i++) {
        const char *name = fc_as_utf8(PyTuple_GetItem(args, i));

        ecs_entity_t entity = ecs_entity_init(world, &(ecs_entity_desc_t){
            .name = name,
            .use_low_id = true,
        });

        if (!entity) {
            PyErr_Format(PyExc_RuntimeError
                , "Failed to initialize tag %s in %R"
                , name
                , (PyObject *)self
                );
            Py_CLEAR(tuple);
            return NULL;
        }

        Entity_t *item = Entity_make(self, entity);
        if (!item || PyTuple_SetItem(tuple, i, (PyObject *)item) < 0) {
            Py_CLEAR(tuple);
            return NULL;
        }
    }

    return tuple;
}

static PyMethodDef World_methods[] = {
    { "__enter__", (PyCFunction)World_enter, METH_NOARGS },
    { "__exit__", (PyCFunction)World_exit, METH_VARARGS },
    { "delete_with", (PyCFunction)World_delete_with, METH_O },
    { "each", (PyCFunction)World_each, METH_O },
    { "entity", (PyCFunction)(void (*)(void))World_entity, METH_VARARGS | METH_KEYWORDS },
    { "query", (PyCFunction)World_query, METH_O },
    { "readonly", (PyCFunction)World_readonly, METH_NOARGS },
    { "remove_all", (PyCFunction)World_remove_all, METH_O },
    { "tags", (PyCFunction)World_tags, METH_VARARGS },
    { NULL },
};

static PyGetSetDef World_getset[] = {
    { "scope", (getter)World_G_scope, (setter)World_S_scope },
    { NULL },
};

static /* const */ PySlot World_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.World"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS world"),
    PySlot_FUNC(Py_tp_new, (void (*)(void))World_new),
    PySlot_SIZE(Py_tp_basicsize, sizeof(World_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT),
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
