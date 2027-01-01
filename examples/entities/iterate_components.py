# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/entities/iterate_components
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
from dataclasses import dataclass, field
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

@dataclass
class Velocity(NativeEndianCDataMixIn):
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

with fc.World() as world:
    position = world.entity("Position", id="low", layout=Position.layout())
    velocity = world.entity("Velocity", id="low", layout=Velocity.layout())
    human, eats, apples = world.tags("Human", "Eats", "Apples")

    bob = world.entity("Bob", components=(position, velocity, eats.pair(apples),))
    bob.set(position, Position(10,20).to_ctype())
    bob.set(velocity, Velocity(1,1).to_ctype())

    def format(id):
        match id:
            case fc.Pair(): return f"P(r={id.relation}, t={id.target})"
            case fc.Value(): return f"V(r={id.relation}, v={id.value})"
            case fc.Entity(): return f"{id}"
            case _: raise TypeError()

    print("Bob's components:", *map(str, bob.type))
    for i, component in enumerate(bob.type):
        print(f"{i}: {format(component)}")

    print("Position's components:", *map(str, position.type))
    for i, component in enumerate(position.type):
        print(f"{i}: {format(component)}")

    fcc = world[["flecs", "core", "Component"]]
    print("Component's components:", *map(str, fcc.type))
    for i, component in enumerate(fcc.type):
        print(f"{i}: {format(component)}")

#
