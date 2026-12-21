/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

#include <assert.h>
#include <string.h>

#include "entity.h"
#include "world.h"
#include "x-flecs.h"

int
fc_lookup_path_iter(ecs_world_t *world, ecs_entity_t entity, PyObject *iter, ecs_entity_t *result) {
    PyObject *item;
    while ((item = PyIter_Next(iter))) {
        if (!PyUnicode_Check(item)) {
            PyErr_Format(PyExc_TypeError, "Expected str in %R, got %R", iter, item);
            Py_DECREF(item);
            Py_DECREF(iter);
            return -1;
        }

        const char *name = fc_as_utf8(item);
        if (!name) {
            Py_DECREF(item);
            Py_DECREF(iter);
            return -1;
        }

        entity = ecs_lookup_child(world, entity, name);

        Py_DECREF(item);
        if (!entity) {
            Py_DECREF(iter);
            return 0;
        }
    }

    Py_DECREF(iter);
    if (PyErr_Occurred())
        return -1;

    *result = entity;
    return entity != 0;
}

const char *
fc_as_utf8(PyObject *value) {
    Py_ssize_t size;
    const char *string = PyUnicode_AsUTF8AndSize(value, &size);
    if (!string)
        return NULL;

    if (!memchr(string, '\0', size))
        return string;

    PyErr_Format(PyExc_ValueError
            , "Embedded NUL in string %R"
            , value
            );

    return NULL;
}

int
fc_unpack_n_uint32s(PyObject *tuple, size_t n, uint32_t *out[]) {
    assert(PyTuple_Check(tuple));

    Py_ssize_t len = PyTuple_Size(tuple);
    if ((size_t)len != n) {
        PyErr_Format(PyExc_ValueError
            , "expected tuple of length %zu, got %zd"
            , n
            , len
            );
        return -1;
    }

    for (size_t i = 0 ; i < n ; ++i) {
        PyObject *item = PyTuple_GetItem(tuple, i);
        if (!item || PyLong_AsUInt32(item, out[i]) < 0)
            return -1;
    }

    return 0;
}

static bool
fc_type_match(PyObject *item, size_t n_types, PyTypeObject *types[]) {
    for (size_t i = 0 ; i < n_types ; ++i)
        if (types[i] == &PyUnicode_Type
            ? PyUnicode_Check(item)
            : PyObject_TypeCheck(item, types[i])
            ) return true;

    return false;
}

static PyObject *
fc_type_list_error(Py_ssize_t n_types, PyTypeObject *types[], PyObject *object) {
    PyObject *names = PyList_New(n_types);
    if (!names)
        return NULL;

    for (Py_ssize_t i = 0; i < n_types; i++) {
        PyObject *name
            = types[i] == Py_TYPE(Py_None) ? PyUnicode_FromString("None")
            : types[i] == &PyEllipsis_Type ? PyUnicode_FromString("...")
            : PyUnicode_FromFormat("%N", types[i])
            ;
        if (!name || PyList_SetItem(names, i, name))
            goto bail;
    }

    PyObject *pipe = PyUnicode_FromString(" | ");
    if (!pipe)
        goto bail;

    PyObject *expected = PyUnicode_Join(pipe, names);
    if (!expected)
        goto bail;

    Py_CLEAR(names);
    PyErr_Format(PyExc_TypeError
        , "Expected %U, got %R"
        , expected
        , object
        );
    Py_DECREF(expected);

bail:
    Py_XDECREF(names);
    return NULL;
}

int
fc_unpack_n_types(PyObject *tuple, size_t n_types, PyTypeObject *types[], size_t n, PyObject **out[]) {
    assert(PyTuple_Check(tuple));

    Py_ssize_t len = PyTuple_Size(tuple);
    if ((size_t)len != n) {
        PyErr_Format(PyExc_ValueError
            , "expected tuple of length %zu, got %zd"
            , n
            , len
            );
        return -1;
    }

    for (size_t i = 0 ; i < n ; ++i) {
        *out[i] = PyTuple_GetItem(tuple, i);
        if (!*out[i])
            return -1;

        if (!fc_type_match(*out[i], n_types, types)) {
            fc_type_list_error(n_types, types, *out[i]);
            return -1;
        }
    }

    return 0;
}

PyObject *
fc_key_error(PyObject *key) {
    PyErr_SetObject(PyExc_KeyError, key);
    return NULL;
}

/**/
