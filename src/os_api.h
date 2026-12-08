/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_OS_API_H
#define FC_OS_API_H

#include <stdbool.h>

typedef struct _object PyObject;
bool register_OsApi(PyObject *module);
void deregister_OsApi(PyObject *module);

#endif//FC_OS_API_H
