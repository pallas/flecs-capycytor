/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>

#include <stdbool.h>

#include "entity.h"
#include "os_api.h"
#include "world.h"

static struct PyModuleDef module_def = {
    PyModuleDef_HEAD_INIT,
    .m_name = "_core",
    .m_size = -1,
};

static bool
register_Version(PyObject *module) {
    return PyModule_AddStringConstant(module, "__version__", MOD_VERSION) >= 0;
}

PyMODINIT_FUNC
PyInit__core(void) {
    PyObject *module = PyModule_Create(&module_def);

    if ((module
    && register_Version(module)
    && register_OsApi(module) // must be first

    && register_World(module)
    && register_Entity(module)
    )) return module;

    Py_CLEAR(module);
    return NULL;
}

/**/
