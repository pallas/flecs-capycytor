# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/entities/parent_hierarchy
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
from functools import cache
from dataclasses import dataclass, field, fields
from cdataclass import NativeEndianCDataMixIn, meta

@dataclass
class Position(NativeEndianCDataMixIn):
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
        return (ct.sizeof(ctype), ct.alignment(ctype))

    def __add__(self, other):
        if type(other) is not type(self):
            return NotImplemented

        return type(self)(**{
            field.name: getattr(self, field.name) + getattr(other, field.name)
            for field in fields(self)
            if field.init
        })

with fc.World() as world:
    position = world.entity("Position", id="low", layout=Position.layout())
    star, planet, moon = world.tags("Star", "Planet", "Moon")

    sun = world.entity("Sun", components=(star, position))
    sun.set(position, Position(1, 1).to_ctype())

    mercury = world.entity("Mercury", parent=sun, components=(planet, position))
    mercury.set(position, Position(1, 1).to_ctype())

    venus = world.entity("Venus", parent=sun, components=(planet, position))
    venus.set(position, Position(2, 2).to_ctype())

    earth = world.entity("Earth", parent=sun, components=(planet, position))
    earth.set(position, Position(3, 3).to_ctype())

    moon = world.entity("Moon", parent=earth, components=(moon, position))
    moon.set(position, Position(0.1, 0.1).to_ctype())

    childof = world['ChildOf']
    print(f"Child of Earth? { moon.has(childof.pair(earth)) }")
    print(f"Moon found: { moon.path }")

    def walk(entity, old):
        new = old + Position.from_buffer_copy(entity.get(position))
        yield entity, new
        for child in entity:
            yield from walk(child, new)

    for entity, xy in walk(sun, Position(0, 0)):
        print(entity, *map(str, entity.type), xy)

    moon.parent = venus
    print(f"Child of Earth? { moon.has(childof.pair(earth)) }")
    print(f"Moon found: { moon.path }")

#
