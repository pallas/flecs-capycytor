/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#define PY_SSIZE_T_CLEAN
#define Py_LIMITED_API 0x030F0000
#include <Python.h>

static struct PyModuleDef module_def = {
    PyModuleDef_HEAD_INIT,
    .m_name = "_core",
    .m_size = -1,
};

PyMODINIT_FUNC
PyInit__core(void) {
    PyObject *module = PyModule_Create(&module_def);
    if (NULL == module)
        return NULL;

    if (PyModule_AddStringConstant(module, "__version__", MOD_VERSION) < 0) {
        Py_DECREF(module);
        return NULL;
    }

    return module;
}

/**/
