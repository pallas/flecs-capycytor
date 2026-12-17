# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

def test_create(world):
    from flecs_capycytor import World
    assert isinstance(world, World)


def test_contains(world, entities):
    xs = entities("a", "a.b", "a.c", "d", "a.c.e")
    assert all(x in world for x in xs)

#
