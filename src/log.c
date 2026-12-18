/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

static PyObject *
Log_level(PyObject *self, PyObject *args) {
    PyObject *arg = Py_None;
    if (!PyArg_ParseTuple(args, "|O:level", &arg))
        return NULL;

    if (Py_IsNone(arg))
        return PyLong_FromLong(ecs_log_get_level());

    int level = PyLong_AsInt(arg);
    if (level == -1 && PyErr_Occurred())
        return NULL;

    return PyLong_FromLong(ecs_log_set_level(level));
}

static PyObject *
Log_colors(PyObject *self, PyObject *args) {
    PyObject *arg = Py_None;
    if (!PyArg_ParseTuple(args, "|O:colors", &arg))
        return NULL;

    if (Py_IsNone(arg)) {
        bool last = ecs_log_enable_colors(false);
        ecs_log_enable_colors(last);
        return PyBool_FromLong(last);
    }

    int enabled = PyObject_IsTrue(arg);
    if (enabled < 0)
        return NULL;

    return PyBool_FromLong(ecs_log_enable_colors(enabled));
}

static PyObject *
Log_timestamp(PyObject *self, PyObject *args) {
    PyObject *arg = Py_None;
    if (!PyArg_ParseTuple(args, "|O:timestamp", &arg))
        return NULL;

    if (Py_IsNone(arg)) {
        bool last = ecs_log_enable_timestamp(false);
        ecs_log_enable_timestamp(last);
        return PyBool_FromLong(last);
    }

    int enabled = PyObject_IsTrue(arg);
    if (enabled < 0)
        return NULL;

    return PyBool_FromLong(ecs_log_enable_timestamp(enabled));
}

static PyObject *
Log_timedelta(PyObject *self, PyObject *args) {
    PyObject *arg = Py_None;
    if (!PyArg_ParseTuple(args, "|O:timedelta", &arg))
        return NULL;

    if (Py_IsNone(arg)) {
        bool last = ecs_log_enable_timedelta(false);
        ecs_log_enable_timedelta(last);
        return PyBool_FromLong(last);
    }

    int enabled = PyObject_IsTrue(arg);
    if (enabled < 0)
        return NULL;

    return PyBool_FromLong(ecs_log_enable_timedelta(enabled));
}

static PyObject *
Log_log(PyObject *self, PyObject *args) {
    Py_ssize_t argc = PyTuple_Size(args);
    if (argc < 2)
        return PyErr_Format(PyExc_TypeError
            , "Expected print(level, format, ...args)"
            );

    int level = PyLong_AsInt(PyTuple_GetItem(args, 0));
    if (level == -1 && PyErr_Occurred())
        return NULL;

    PyObject *message = NULL;
    PyObject *format = PyTuple_GetItem(args, 1);
    if (argc == 2) {
        message = PyObject_Str(format);
    } else {
        PyObject *values = PyTuple_GetSlice(args, 2, argc);
        if (!values)
            return NULL;

        message = PyUnicode_Format(format, values);
        Py_DECREF(values);
    }

    if (!message)
        return NULL;

    const char *str = PyUnicode_AsUTF8AndSize(message, NULL);
    if (!str) {
        Py_DECREF(message);
        return NULL;
    }

    ecs_log(level, "%s", str);
    Py_DECREF(message);
    Py_RETURN_NONE;
}

static PyMethodDef Log_methods[] = {
    { "level", Log_level, METH_VARARGS, NULL },
    { "colors", Log_colors, METH_VARARGS, NULL },
    { "timestamp", Log_timestamp, METH_VARARGS, NULL },
    { "timedelta", Log_timedelta, METH_VARARGS, NULL },
    { "log", Log_log, METH_VARARGS, NULL },
    { NULL },
};

static PyModuleDef Log_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "_log",
    .m_size = -1,
    .m_methods = Log_methods,
};

bool
register_Log(PyObject *module) {
    return PyModule_Add(module, "_log", PyModule_Create(&Log_module)) >= 0;
}

/**/
