# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/queries/hierarchies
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
    ecs_with = lambda e : world["flecs.core.With"].pair(e)
    world_transform = world.entity("WorldTransform", layout=Vector.layout())
    local_transform = world.entity("LocalTransform", layout=Vector.layout(),
        components=(ecs_with(world_transform),))

    sun = world.entity("Sun", childof=None)
    sun.set(local_transform, Vector(1, 1).to_ctype())

    mercury = world.entity("Mercury", childof=sun)
    mercury.set(local_transform, Vector(1, 1).to_ctype())

    venus = world.entity("Venus", childof=sun)
    venus.set(local_transform, Vector(2, 2).to_ctype())

    earth = world.entity("Earth", childof=sun)
    earth.set(local_transform, Vector(3, 3).to_ctype())

    moon = world.entity("Moon", childof=earth)
    moon.set(local_transform, Vector(0.1, 0.1).to_ctype())

    iter = iter(world.query(",".join([
        "[in] LocalTransform",
        "[out] WorldTransform",
        "[in] ?WorldTransform(cascade)",
    ])))

    for entity in iter:
        ps = p_in, p_out, p_up = [
            None if (buffer := iter[i]) is None
            else Vector.from_buffer_copy(buffer) if buffer.readonly
            else Vector.from_buffer(buffer)
            for i in range(3)
        ]
        p_out = p_in + p_up if p_up is not None else p_in
        iter[1].cast("B")[:] = bytes(p_out.to_ctype())

    iter = world.each(world_transform)
    for entity in iter:
        vector = Vector.from_buffer_copy(iter[0])
        print(f"{entity}: {{{vector.x}, {vector.y}}}")

#
