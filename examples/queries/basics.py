# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/queries/basics
#
# Upstream portions
# * copyright Sander Mertens
# * copyright Meta Platforms, Inc. and affiliates
# * licensed under MIT, see vendor/flecs/LICENSE
#
# Original contributions and modifications...
# * copyright Derrick Lyndon Pallas
# * offered under 0BSD, see LICENSE.0BSD

import ctypes as ct
import flecs_capycytor as fc

from cdataclass import NativeEndianCDataMixIn, meta
from dataclasses import dataclass, field, fields
from functools import cache
from struct import calcsize

@dataclass
class Vector(NativeEndianCDataMixIn):
    x: float = field(metadata=meta(ct.c_double))
    y: float = field(metadata=meta(ct.c_double))

    @classmethod
    @cache
    def format(klass):
        return memoryview(klass.ctype()()).format

    @classmethod
    @cache
    def layout(klass):
        ctype = klass.ctype()
        assert ct.sizeof(ctype) == calcsize("<2d")
        return ("<2d", ct.alignment(ctype))

    def __add__(self, other):
        if type(other) is not type(self):
            return NotImplemented

        return type(self)(**{
            field.name: getattr(self, field.name) + getattr(other, field.name)
            for field in fields(self)
            if field.init
        })


with fc.World() as world:
    position = world.entity("Position", layout=Vector.layout())
    velocity = world.entity("Velocity", layout=Vector.layout())

    def make(name, pxy, vxy):
        entity = world.entity(name)

        if pxy is not None:
            entity.set(position, Vector(*pxy).to_ctype())

        if vxy is not None:
            entity.set(velocity, Vector(*vxy).to_ctype())

        return entity

    e1 = make("e1", (10,20), (1,2))
    e2 = make("e2", (10,20), (3,4))
    e3 = make("e3", (10,20), None)

    for entity in world.query("[inout] Position, [in] Velocity"):
        pxy = Vector.from_buffer_copy(entity.get(position))
        vxy = Vector.from_buffer_copy(entity.get(velocity))
        pxy += vxy
        entity.set(position, pxy.to_ctype())
        print(f"{entity.name}: {{{pxy.x}, {pxy.y}}}")

#
