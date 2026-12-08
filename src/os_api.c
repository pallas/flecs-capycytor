/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>

#include <flecs.h>
#include <string.h>

#include "os_api.h"

static void
fc_init(void) {
}

static void
fc_fini(void) {
}

static void *
fc_malloc(ecs_size_t size) {
    return PyMem_RawMalloc(size);
}

static void *
fc_calloc(ecs_size_t size) {
    return PyMem_RawCalloc(1, size);
}

static void *
fc_realloc(void *ptr, ecs_size_t size) {
    return PyMem_RawRealloc(ptr, size);
}

static void
fc_free(void *ptr) {
    PyMem_RawFree(ptr);
}

static char *
fc_strdup(const char *str) {
    size_t size = strlen(str) + 1;
    char *copy = PyMem_RawMalloc(size);
    return copy ? memcpy(copy, str, size) : NULL;
}

typedef struct {
    ecs_os_thread_callback_t callback;
    void *param;
    void *result;
    PyThread_type_lock lock;
} fc_future_t;

static void
fc_future_start(void *handle) {
    fc_future_t *future = (fc_future_t*)handle;
    future->result = future->callback(future->param);
    PyThread_release_lock(future->lock);
}

static ecs_os_thread_t
fc_thread_new(ecs_os_thread_callback_t callback, void *param) {
    fc_future_t *future = (fc_future_t*)PyMem_RawMalloc(sizeof(fc_future_t));
    if (!future)
        return 0;

    *future = (fc_future_t){
    .callback = callback,
    .param = param,
    .result = NULL,
    .lock = PyThread_allocate_lock(),
    };

    if (!future->lock) {
        PyMem_RawFree(future);
        return 0;
    }

    PyThread_acquire_lock(future->lock, WAIT_LOCK);
    static const unsigned long invalid_thread_id = (unsigned long)-1;
    if (invalid_thread_id == PyThread_start_new_thread(fc_future_start, future)) {
        PyThread_release_lock(future->lock);
        PyThread_free_lock(future->lock);
        PyMem_RawFree(future);
        return 0;
    }

    return (ecs_os_thread_t)future;
}

static void *
fc_thread_join(ecs_os_thread_t handle) {
    fc_future_t *future = (fc_future_t*)handle;
    PyThread_acquire_lock(future->lock, WAIT_LOCK);
    void *result = future->result;
    PyThread_release_lock(future->lock);
    PyThread_free_lock(future->lock);
    PyMem_RawFree(future);
    return result;
}

static ecs_os_thread_id_t
fc_thread_self(void) {
    return PyThread_get_thread_ident();
}

static void
fc_abort() {
    Py_FatalError("flecs_capycytor abort");
}

static PyObject *fc_logging_logger_log = NULL;

static int
fc_init_log(const char *module) {
    Py_CLEAR(fc_logging_logger_log);

    PyObject *logging = PyImport_ImportModule("logging");
    if (!logging)
        return ~0;

    PyObject *logging_logger = PyObject_CallMethod(logging, "getLogger", "s", module);
    Py_DECREF(logging);
    if (!logging_logger)
        return ~0;

    fc_logging_logger_log = PyObject_GetAttrString(logging_logger, "log");
    Py_DECREF(logging_logger);
    if (!fc_logging_logger_log)
        return ~0;

    return 0;
}

static void
fc_log(int32_t level, const char *file, int32_t line, const char *msg) {
    if (!fc_logging_logger_log)
        return;

    int severity;
    switch (level) {
    case -4 : severity = 50; break; /* CRITICAL */
    case -3 : severity = 40; break; /* ERROR */
    case -2 : severity = 30; break; /* WARNING */
    case -1 : /**/
    case  0 : severity = 20; break; /* INFO */
    case  1 : /**/
    case  2 : /**/
    case  3 : severity = 10; break; /* DEBUG */
    default : severity =  5; break; /* TRACE*/
    }

    PyGILState_STATE gil = PyGILState_Ensure();
    PyObject *exc = PyErr_GetRaisedException();
    PyObject *result = PyObject_CallFunction(
        fc_logging_logger_log, "is", severity, msg);

    if (!result)
        PyErr_WriteUnraisable(fc_logging_logger_log);
    else
        Py_DECREF(result);

    PyErr_SetRaisedException(exc);
    PyGILState_Release(gil);
}

bool
register_OsApi(PyObject *module) {
    ecs_os_set_api_defaults();
    ecs_os_api_t api = ecs_os_get_api();

    api.init_ = fc_init;
    api.fini_ = fc_fini;

    api.malloc_ = fc_malloc;
    api.realloc_ = fc_realloc;
    api.calloc_ = fc_calloc;
    api.free_ = fc_free;

    api.strdup_ = fc_strdup;

    api.thread_new_ = fc_thread_new;
    api.thread_join_ = fc_thread_join;
    api.thread_self_ = fc_thread_self;

    api.abort_ = fc_abort;
    if (fc_init_log("flecs_capycytor"))
        return false;
    api.log_ = fc_log;

    ecs_os_set_api(&api);

    return true;
}

void
deregister_OsApi(PyObject *module) {
    Py_CLEAR(fc_logging_logger_log);
}

/**/
