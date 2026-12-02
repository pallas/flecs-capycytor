/* SPDX-License-Identifier: MIT */
/* Author: Derrick Lyndon Pallas <derrick@pallas.us> */
#pragma once
#ifndef FC_WORLD_H
#define FC_WORLD_H

#include <stdbool.h>

typedef struct _object PyObject;
bool register_World(PyObject *module);

#endif//FC_WORLD_H
