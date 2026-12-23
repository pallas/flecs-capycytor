/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

#include "context.h"

#include <assert.h>

PyTypeObject *Context_type = NULL;

typedef struct Context_t {
    PyObject_HEAD
    PyObject *object, *args;
    PyCFunction enter, exit;
} Context_t;

PyObject*
Context_make(PyObject *object, PyObject *args, PyCFunction enter, PyCFunction exit) {
    Context_t *self = (Context_t *)PyType_GenericAlloc(Context_type, 0);
    if (!self) {
        PyErr_Format(PyExc_RuntimeError
            , "Failed to initialize %N[%T]"
            , Context_type
            , object
            );
        return NULL;
    }

    self->object = Py_XNewRef(object);
    self->args = Py_XNewRef(args);
    self->enter = enter;
    self->exit = exit;

    return (PyObject *)self;
}

static void
Context_dealloc(Context_t *self) {
    assert(PyObject_TypeCheck((PyObject *)self, Context_type));
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    Py_CLEAR(self->args);
    Py_CLEAR(self->object);
    release((PyObject *)self);
    Py_CLEAR(type);
}

static PyObject*
Context_enter(Context_t *self, PyObject *unused) {
    assert(PyObject_TypeCheck((PyObject *)self, Context_type));
    if (!self->enter)
        Py_RETURN_NONE;

    return self->enter(self->object, self->args);
}

static PyObject*
Context_exit(Context_t *self, PyObject *unused) {
    assert(PyObject_TypeCheck((PyObject *)self, Context_type));
    if (!self->exit)
        Py_RETURN_NONE;

    PyObject *object = self->exit(self->object, self->args);
    Py_CLEAR(self->args);
    Py_CLEAR(self->object);
    return object;
}

static PyMethodDef Context_methods[] = {
    { "__enter__", (PyCFunction)Context_enter, METH_NOARGS },
    { "__exit__", (PyCFunction)Context_exit, METH_VARARGS },
    { NULL },
};

static PyGetSetDef Context_getset[] = {
    { NULL },
};

static /* const */ PySlot Context_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Context"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS context manager"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Context_t)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Context_dealloc),
    PySlot_STATIC_DATA(Py_tp_methods, Context_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Context_getset),
    PySlot_END,
};

bool
register_Context(PyObject *module) {
    Context_type = (PyTypeObject *)PyType_FromSlots(Context_slots);
    return PyModule_AddObjectRef(module, "Context", (PyObject *)Context_type) >= 0;
}

/**/
