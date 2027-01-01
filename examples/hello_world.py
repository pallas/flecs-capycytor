# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/hello_world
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
import numpy as np

from cdataclass import NativeEndianCDataMixIn, meta
from dataclasses import dataclass, field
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
    human, eats, apples, pears = world.tags("Human", "Eats", "Apples", "Pears")

    bob = world.entity("Bob", components=(
        position,
        velocity,
        eats.pair(apples),
    ))
    bob.set(position, Vector(0, 0).to_ctype())
    bob.set(velocity, Vector(1, 2).to_ctype())

    ## TODO: add support for Move system, vs. query batches
    query = world.query("Position, Velocity")

    def move(positions, velocities):
        # TODO: pass in iterator
        position = np.asarray(positions, copy=False)
        velocity = np.asarray(velocities, copy=False)

        position += velocity

    for i in range(2):
        iter(query).batch(move)

    pos = Vector.from_buffer_copy(bob.get(position))
    print(f"{bob.name}'s position is ({pos.x}, {pos.y})")

#
