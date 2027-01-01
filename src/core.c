/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#include "common.h"

#include <stdbool.h>

#include "buffer.h"
#include "context.h"
#include "entity.h"
#include "iter.h"
#include "log.h"
#include "os_api.h"
#include "pair.h"
#include "query.h"
#include "value.h"
#include "world.h"
#include "x-flecs.h"

static void fc__core_free(void *module);

static bool
register_Version(PyObject *module) {
    return PyModule_AddStringConstant(module, "__version__", MOD_VERSION) >= 0;
}

static PyObject*
fc__core_abort(PyObject *self, PyObject *arg) {
    PyObject *repr = PyObject_Repr(arg);

    const char *msg = repr ? fc_as_utf8(repr) : NULL;
    if (!msg)
        PyErr_Clear();

    if (true)
        ecs_abort(ECS_INVALID_OPERATION, "%s", msg ? msg : "<unrepresentable object>");

    Py_XDECREF(repr);
    Py_UNREACHABLE();
    return NULL;
}

static PyMethodDef module_methods[] = {
    { "_abort", fc__core_abort, METH_O, NULL },
    { NULL },
};

static struct PyModuleDef module_def = {
    PyModuleDef_HEAD_INIT,
    .m_name = "_core",
    .m_size = -1,
    .m_free = fc__core_free,
    .m_methods = module_methods,
};

PyMODINIT_FUNC
PyInit__core(void) {
    PyObject *module = PyModule_Create(&module_def);

    if ((module
    && register_Version(module)
    && register_OsApi(module) // must be first
    && register_Log(module)

    && register_Buffer(module)
    && register_Context(module)
    && register_Entity(module)
    && register_Iter(module)
    && register_Pair(module)
    && register_Query(module)
    && register_Value(module)
    && register_World(module)

    )) return module;

    Py_CLEAR(module);
    return NULL;
}

static void
fc__core_free(void *module) {
    deregister_OsApi(module); // must be last
}

/**/
