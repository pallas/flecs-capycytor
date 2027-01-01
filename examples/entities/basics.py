# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/entities/basics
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

with fc.World() as world:
    position = world.entity("Position", id="low", layout=Position.layout())

    bob = world.entity("Bob", components=world.tags("Walking"))

    bob.set(position, Position(10, 20).to_ctype())
    print(Position.from_buffer_copy(bob.get(position)))

    bob.set(position, Position(20, 30).to_ctype())

    alice = world.entity("Alice", components=world.tags("Walking"))

    alice.set(position, Position(10, 20).to_ctype())

    print(*map(str, alice.type))

    for entity in world.each(position):
        print(entity.name, Position.from_buffer_copy(entity.get(position)))

#
