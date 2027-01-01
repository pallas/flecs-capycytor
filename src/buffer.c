/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"
#include "buffer.h"

#include "world.h"

PyTypeObject *Buffer_type = NULL;

typedef struct Buffer_t {
    PyObject_VAR_HEAD
    World_t *world;
    Py_buffer buffer;
    Py_ssize_t shape;
    Py_ssize_t strides;
    Py_ssize_t suboffset;
    int32_t exports;
    void *rows[];
} Buffer_t;

PyObject*
Buffer_make_dense(World_t *world,
        void *data, Py_ssize_t size, Py_ssize_t count,
        bool readonly, const char *format) {

    assert(PyObject_TypeCheck((PyObject *)world, World_type));

    Buffer_t *self = (Buffer_t *)PyType_GenericAlloc(Buffer_type, 0);
    if (!self)
        return NULL;

    World_pin(world);

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->exports = 0;
    self->shape = count;
    self->strides = size;

    self->buffer = (Py_buffer) {
        .buf = data,
        .len = size * count,
        .itemsize = size,
        .readonly = readonly,
        .ndim = 1,
        .shape = &self->shape,
        .strides = &self->strides,
        .format = (char*)format,
    };

    PyObject *view = PyMemoryView_FromObject((PyObject *)self);
    Py_DECREF((PyObject *)self);
    return view;
}

PyObject*
Buffer_make_shared(World_t *world,
        void *data, Py_ssize_t size, Py_ssize_t count,
        bool readonly, const char *format) {

    assert(PyObject_TypeCheck((PyObject *)world, World_type));

    Buffer_t *self = (Buffer_t *)PyType_GenericAlloc(Buffer_type, 0);
    if (!self)
        return NULL;

    World_pin(world);

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->exports = 0;
    self->shape = count;
    self->strides = 0;

    self->buffer = (Py_buffer) {
        .buf = data,
        .len = size * count,
        .itemsize = size,
        .readonly = readonly,
        .ndim = 1,
        .shape = &self->shape,
        .strides = &self->strides,
        .format = (char*)format,
    };

    PyObject *view = PyMemoryView_FromObject((PyObject *)self);
    Py_DECREF((PyObject *)self);
    return view;
}

PyObject*
Buffer_make_sparse(World_t *world,
        void **rows[], Py_ssize_t size, Py_ssize_t count,
        bool readonly, const char *format) {

    assert(PyObject_TypeCheck((PyObject *)world, World_type));

    Buffer_t *self = (Buffer_t *)PyType_GenericAlloc(Buffer_type, count);
    if (!self)
        return NULL;

    World_pin(world);

    self->world = (World_t *)Py_NewRef((PyObject *)world);
    self->exports = 0;
    self->shape = count;
    self->strides = sizeof(void *);
    self->suboffset = 0;

    self->buffer = (Py_buffer) {
        .buf = self->rows,
        .len = size * count,
        .itemsize = size,
        .readonly = readonly,
        .ndim = 1,
        .shape = &self->shape,
        .strides = &self->strides,
        .suboffsets = &self->suboffset,
        .format = (char*)format,
    };

    PyObject *view = PyMemoryView_FromObject((PyObject *)self);
    *rows = view ? self->rows : NULL;
    Py_DECREF((PyObject *)self);
    return view;
}

static void
Buffer_dealloc(Buffer_t *self) {
    assert(!self->exports);
    PyTypeObject *type = Py_TYPE((PyObject *)self);
    freefunc release = (freefunc)PyType_GetSlot(type, Py_tp_free);

    if (self->world) {
        World_unpin(self->world);
        Py_CLEAR(self->world);
    }

    release((PyObject *)self);
    Py_CLEAR(type);
}

static int
Buffer_getbuffer(Buffer_t *self, Py_buffer *view, int flags) {
    view->obj = NULL;

    if (!self->world) {
        PyErr_Format(PyExc_BufferError
            , "Buffer %R already released"
            , (PyObject *)self
            );
        return -1;
    }

#define FC_PYBUF_FLAG(flags, name) ( (PyBUF_ ## name) == ((flags) & (PyBUF_ ## name)) )
    const bool format = FC_PYBUF_FLAG(flags, FORMAT);
    const bool indirect = FC_PYBUF_FLAG(flags, INDIRECT);
    const bool nd = FC_PYBUF_FLAG(flags, ND);
    const bool strides = FC_PYBUF_FLAG(flags, STRIDES);
    const bool writable = FC_PYBUF_FLAG(flags, WRITABLE);

    const bool any_contiguous = FC_PYBUF_FLAG(flags, ANY_CONTIGUOUS);
    const bool c_contiguous = FC_PYBUF_FLAG(flags, C_CONTIGUOUS);
    const bool f_contiguous = FC_PYBUF_FLAG(flags, F_CONTIGUOUS);
#undef FC_PYBUF_FLAG

    if (format && !self->buffer.format) {
        PyErr_Format(PyExc_BufferError
            , "%R is formless and void"
            , (PyObject *)self
            );
        return -1;
    }

    if (!indirect && self->buffer.suboffsets) {
        PyErr_Format(PyExc_BufferError
            , "%R requires indirect buffer access"
            , (PyObject *)self
            );
        return -1;
    }

    if (writable && self->buffer.readonly) {
        PyErr_Format(PyExc_BufferError
            , "%R is read-only"
            , (PyObject *)self
            );
        return -1;
    }

    if (any_contiguous && !PyBuffer_IsContiguous(&self->buffer, 'A')) {
        PyErr_Format(PyExc_BufferError
            , "%R is not contiguous"
            , (PyObject *)self
            );
        return -1;
    }

    if ((!strides || c_contiguous) && !PyBuffer_IsContiguous(&self->buffer, 'C')) {
        PyErr_Format(PyExc_BufferError
            , "%R is not C-contiguous"
            , (PyObject *)self
            );
        return -1;
    }

    if (f_contiguous && !PyBuffer_IsContiguous(&self->buffer, 'F')) {
        PyErr_Format(PyExc_BufferError
            , "%R is not F-contiguous"
            , (PyObject *)self
            );
        return -1;
    }

    *view = self->buffer;

    if (!format) view->format = NULL;
    if (!indirect) view->suboffsets = NULL;
    if (!nd) view->shape = NULL;
    if (!strides) view->strides = NULL;

    view->obj = Py_NewRef((PyObject *)self);

    ecs_os_ainc(&self->exports);
    return 0;
}

static void
Buffer_releasebuffer(Buffer_t *self, Py_buffer *view) {
    if (!ecs_os_adec(&self->exports)) {
        World_t *world = self->world;
        self->world = NULL;
        self->buffer.buf = NULL;
        World_unpin(world);
        Py_DECREF(world);
    }
}


static PyMethodDef Buffer_methods[] = {
    { NULL },
};

static PyGetSetDef Buffer_getset[] = {
    { NULL },
};

static /* const */ PySlot Buffer_slots[] = {
    PySlot_STATIC_DATA(Py_tp_name, "flecs_capycytor.Buffer"),
    PySlot_STATIC_DATA(Py_tp_doc, "Flecs ECS buffer"),
    PySlot_SIZE(Py_tp_basicsize, sizeof(Buffer_t)),
    PySlot_SIZE(Py_tp_itemsize, sizeof(void *)),
    PySlot_UINT64(Py_tp_flags, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION),
    PySlot_FUNC(Py_tp_dealloc, (void (*)(void))Buffer_dealloc),
    PySlot_FUNC(Py_bf_getbuffer, (void (*)(void))Buffer_getbuffer),
    PySlot_FUNC(Py_bf_releasebuffer, (void (*)(void))Buffer_releasebuffer),
    PySlot_STATIC_DATA(Py_tp_methods, Buffer_methods),
    PySlot_STATIC_DATA(Py_tp_getset, Buffer_getset),
    PySlot_END,
};

bool
register_Buffer(PyObject *module) {
    Buffer_type = (PyTypeObject *)PyType_FromSlots(Buffer_slots);
    return PyModule_AddObjectRef(module, "_Buffer", (PyObject *)Buffer_type) >= 0;
}

/**/
