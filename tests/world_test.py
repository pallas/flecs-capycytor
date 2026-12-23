# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_create(world):
    from flecs_capycytor import World
    assert isinstance(world, World)


def test_contains(world, entities):
    xs = entities("a", "a.b", "a.c", "d", "a.c.e")
    assert all(x in world for x in xs)


def test_defer(world):
    a = world.entity(name="foo")
    with world.readonly() as ro:
        a.enabled = False
        assert a.enabled # deferred

        with pytest.raises(BufferError):
            a.name = "quux"

        with pytest.raises(BufferError):
            world.entity(name="bar")

    assert "bar" not in world
    assert "foo" in world
    assert not a.enabled # now merged
    assert world["foo"] == a

#
