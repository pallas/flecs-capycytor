# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_create(world):
    e = world.entity()

    assert e.valid
    assert e.alive
    assert e.exists
    assert e.enabled
    assert e in world


def test_create_fixed_id(world):
    e = world.entity_id(10000)

    assert e.id == 10000
    assert e.valid
    assert e.alive
    assert e.exists
    assert e.enabled


def test_duplicate_id(world):
    e = world.entity()

    with pytest.raises(ValueError):
        world.entity_id(e.id)


def test_recycle_fixed_id(world):
    e = world.entity()
    e.delete()

    f = world.entity_id(e.id)

    assert f.valid
    assert f.alive

    assert not e.valid

    assert e.id == f.id
    assert e.version != f.version
    assert e != f


def test_recycle(world):
    e = world.entity()
    e.delete()

    f = world.entity()

    assert f.alive

    assert not e.valid

    assert e.id == f.id
    assert e.version != f.version
    assert e != f


def test_clear(world):
    e = world.entity()
    e.name = "name"

    assert e.name == "name"

    e.clear()

    assert e.valid
    assert e.alive
    assert e.exists
    assert e.enabled
    assert e.name is None
    assert e in world


def test_delete(world):
    e = world.entity()
    e.delete()

    assert not e.valid
    assert not e.alive
    assert e not in world


def test_enabled(world):
    e = world.entity()

    assert e.enabled

    e.enabled = False
    assert e.alive
    assert not e.enabled
    assert e in world

    e.enabled = True
    assert e.alive
    assert e.enabled

    with pytest.raises(TypeError):
        del e.enabled


def test_orphaned(world):
    e = world.entity()

    world.__exit__()

    assert not e.valid

    with pytest.raises(ReferenceError):
        e.enabled = False


def test_equality(world):
    e = world.entity()
    f = world.entity()

    assert e == world[e.id]
    assert e != f
    assert e != None
    assert e != e.id


def test_cross_world_equality(world, other):
    e = world.entity()
    f = other.entity_id(e.id)

    assert e.id == f.id
    assert e != f
    assert e not in other
    assert f not in world


def test_cross_world_parenting(world, other):
    e = world.entity()
    f = other.entity()

    with pytest.raises(ValueError):
        e.parent = f

    assert e.parent is None


def test_hash(world):
    e = world.entity()
    f = world[e.id]

    assert e == f
    assert hash(e) == hash(f)
    assert len({ e, f }) == 1
    assert f in { e }


def test_stability(world):
    e = world.entity()
    xs = { e }
    e.delete()

    f = world.entity_id(e.id)

    assert e.id == f.id
    assert e in xs
    assert f not in xs


def test_freshness(world):
    e = world.entity()
    e.delete()

    f = world.entity_id(e.id)

    assert e.id == f.id
    assert e not in world
    assert f in world
    assert world[e.id] == f

#
