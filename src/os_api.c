/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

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
    char *copy = (char *)fc_malloc(size);
    return copy ? memcpy(copy, str, size) : NULL;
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
        return -1;

    PyObject *logging_logger = PyObject_CallMethod(logging, "getLogger", "s", module);
    Py_DECREF(logging);
    if (!logging_logger)
        return -1;

    fc_logging_logger_log = PyObject_GetAttrString(logging_logger, "log");
    Py_DECREF(logging_logger);
    if (!fc_logging_logger_log)
        return -1;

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

static ecs_os_mutex_t
fc_mutex_new(void) {
    return (ecs_os_mutex_t)PyThread_allocate_lock();
}

static void
fc_mutex_free(ecs_os_mutex_t handle) {
    PyThread_type_lock mutex = (PyThread_type_lock)handle;
    PyThread_free_lock((PyThread_type_lock)mutex);
}

static void
fc_mutex_lock(ecs_os_mutex_t handle) {
    PyThread_type_lock mutex = (PyThread_type_lock)handle;
    if (PyThread_acquire_lock(mutex, NOWAIT_LOCK))
        return;

    PyThreadState *state = PyThreadState_Swap(NULL);
    PyThread_acquire_lock(mutex, WAIT_LOCK);
    if (state)
        PyEval_RestoreThread(state);
}

static void
fc_mutex_unlock(ecs_os_mutex_t handle) {
    PyThread_type_lock mutex = (PyThread_type_lock)handle;
    PyThread_release_lock(mutex);
}

typedef struct fc_waiter {
    ecs_os_mutex_t lock;
    struct fc_waiter *next;
} fc_waiter_t;

typedef struct fc_cond {
    ecs_os_mutex_t lock;
    fc_waiter_t *free;
    fc_waiter_t *head;
    fc_waiter_t **tail;
} fc_cond_t;

static ecs_os_cond_t
fc_cond_new(void) {
    fc_cond_t *cond = fc_calloc(sizeof(fc_cond_t));
    if (!cond)
        return 0;

    *cond = (fc_cond_t) {
        .lock = fc_mutex_new(),
        .free = NULL,
        .head = NULL,
        .tail = &cond->head,
    };

    if (cond->lock)
        return (ecs_os_cond_t)cond;

    fc_free(cond);
    return 0;
}

static void
fc_cond_free(ecs_os_cond_t handle) {
    fc_cond_t *cond = (fc_cond_t *)handle;

    if (cond->head)
        fc_abort();

    while(cond->free) {
        fc_waiter_t *waiter = cond->free;
        cond->free = waiter->next;
        fc_mutex_free(waiter->lock);
        fc_free(waiter);
    }

    fc_mutex_free(cond->lock);
    fc_free(cond);
}

static void
fc_cond_wait(ecs_os_cond_t handle, ecs_os_mutex_t mutex) {
    fc_cond_t *cond = (fc_cond_t *)handle;

    fc_mutex_lock(cond->lock);

    fc_waiter_t *waiter = cond->free;
    if (waiter) {
        cond->free = waiter->next;
        waiter->next = NULL;
    } else {
        waiter = (fc_waiter_t *)fc_malloc(sizeof(*waiter));
        if (!waiter) {
            fc_mutex_unlock(cond->lock);
            fc_abort();
            return;
        }

        *waiter = (fc_waiter_t) {
            .next = NULL,
            .lock = fc_mutex_new(),
        };

        if (!waiter->lock) {
            fc_mutex_unlock(cond->lock);
            fc_free(waiter);
            fc_abort();
            return;
        }
    }

    fc_mutex_lock(waiter->lock);

    *cond->tail = waiter;
    cond->tail = &waiter->next;

    fc_mutex_unlock(mutex);
    fc_mutex_unlock(cond->lock);

    fc_mutex_lock(waiter->lock);
    /* ... */
    fc_mutex_unlock(waiter->lock);

    fc_mutex_lock(cond->lock);
    waiter->next = cond->free;
    cond->free = waiter;
    fc_mutex_unlock(cond->lock);

    fc_mutex_lock(mutex);
}

static void
fc_cond_signal(ecs_os_cond_t handle) {
    fc_cond_t *cond = (fc_cond_t *)handle;

    fc_mutex_lock(cond->lock);

    fc_waiter_t *waiter = cond->head;
    if (waiter) {
        cond->head = waiter->next;
        waiter->next = NULL;

        if (!cond->head)
            cond->tail = &cond->head;

        fc_mutex_unlock(waiter->lock);
    }

    fc_mutex_unlock(cond->lock);
}

static void
fc_cond_broadcast(ecs_os_cond_t handle) {
    fc_cond_t *cond = (fc_cond_t *)handle;

    fc_mutex_lock(cond->lock);

    fc_waiter_t *waiter = cond->head;

    cond->head = NULL;
    cond->tail = &cond->head;

    while (waiter) {
        fc_waiter_t *next = waiter->next;
        waiter->next = NULL;
        fc_mutex_unlock(waiter->lock);
        waiter = next;
    }

    fc_mutex_unlock(cond->lock);
}

typedef struct {
    ecs_os_thread_callback_t callback;
    void *param;
    void *result;
    ecs_os_mutex_t lock;
} fc_future_t;

static void
fc_future_start(void *handle) {
    fc_future_t *future = (fc_future_t*)handle;
    future->result = future->callback(future->param);
    fc_mutex_unlock(future->lock);
}

static ecs_os_thread_t
fc_thread_new(ecs_os_thread_callback_t callback, void *param) {
    fc_future_t *future = (fc_future_t*)fc_malloc(sizeof(fc_future_t));
    if (!future)
        return 0;

    *future = (fc_future_t){
        .callback = callback,
        .param = param,
        .result = NULL,
        .lock = fc_mutex_new(),
    };

    if (!future->lock) {
        fc_free(future);
        return 0;
    }

    fc_mutex_lock(future->lock);
    static const unsigned long invalid_thread_id = (unsigned long)-1;
    if (invalid_thread_id != PyThread_start_new_thread(fc_future_start, future))
        return (ecs_os_thread_t)future;

    fc_mutex_unlock(future->lock);
    fc_mutex_free(future->lock);
    fc_free(future);
    return 0;
}

static void *
fc_thread_join(ecs_os_thread_t handle) {
    fc_future_t *future = (fc_future_t*)handle;
    fc_mutex_lock(future->lock);
    void *result = future->result;
    fc_mutex_unlock(future->lock);
    fc_mutex_free(future->lock);
    fc_free(future);
    return result;
}

static ecs_os_thread_id_t
fc_thread_self(void) {
    return PyThread_get_thread_ident();
}

static ecs_os_api_sleep_t fc_native_sleep = NULL;

static void
fc_sleep(int32_t sec, int32_t nanosec) {
    PyThreadState *state = PyThreadState_Swap(NULL);
    fc_native_sleep(sec, nanosec);
    if (state)
        PyEval_RestoreThread(state);
}

#define FC_API(name) api.name ## _ = fc_ ## name

bool
register_OsApi(PyObject *module) {
    ecs_os_set_api_defaults();
    ecs_os_api_t api = ecs_os_get_api();

    FC_API(init);
    FC_API(fini);

    FC_API(malloc);
    FC_API(realloc);
    FC_API(calloc);
    FC_API(free);

    FC_API(strdup);

    FC_API(thread_new);
    FC_API(thread_join);
    FC_API(thread_self);

    FC_API(mutex_new);
    FC_API(mutex_free);
    FC_API(mutex_lock);
    FC_API(mutex_unlock);

    FC_API(cond_new);
    FC_API(cond_free);
    FC_API(cond_signal);
    FC_API(cond_broadcast);
    FC_API(cond_wait);

    if (api.sleep_ && api.sleep_ != fc_sleep) {
        fc_native_sleep = api.sleep_;
        FC_API(sleep);
    }

    FC_API(abort);
    if (fc_init_log("flecs_capycytor"))
        return false;
    FC_API(log);

    api.task_new_ = fc_thread_new;
    api.task_join_ = fc_thread_join;

    ecs_os_set_api(&api);

    return true;
}

#undef FC_API

void
deregister_OsApi(PyObject *module) {
    Py_CLEAR(fc_logging_logger_log);
}

/**/
