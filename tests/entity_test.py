# SPDX-License-Identifier: 0BSD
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
    e = world.entity(id=10000)

    assert e.id == 10000
    assert e.valid
    assert e.alive
    assert e.exists
    assert e.enabled


def test_duplicate_id(world):
    e = world.entity()

    with pytest.raises(ValueError):
        world.entity(id=e.id)


def test_recycle_fixed_id(world):
    e = world.entity()
    e.delete()

    f = world.entity(id=e.id)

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
    e = world.entity("name")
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


def test_disabled(world):
    assert world.entity().enabled
    assert world.entity(enabled=True).enabled
    assert not world.entity(enabled=None).enabled
    assert not world.entity(enabled=False).enabled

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
    f = other.entity(id=e.id)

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

    f = world.entity(id=e.id)

    assert e.id == f.id
    assert e in xs
    assert f not in xs


def test_freshness(world):
    e = world.entity()
    e.delete()

    f = world.entity(id=e.id)

    assert e.id == f.id
    assert e not in world
    assert f in world
    assert world[e.id] == f

@pytest.mark.parametrize("version", (0, 1, 42, 65535))
def test_create_versioned(world, version):
     e = world.entity(id=(10000, version))

     assert e.id == 10000
     assert e.version == version
     assert e.alive
     assert world[e.id] == e


def test_recycle_versioned(world):
    e = world.entity(id=(10000, 42))
    e.delete()

    f = world.entity(id=(e.id, 100))

    assert f.id == e.id
    assert f.version == 100
    assert f.alive
    assert not e.valid
    assert e != f


def test_duplicate_versioned(world):
    e = world.entity(id=(10000, 42))

    with pytest.raises(ValueError):
        world.entity(id=(e.id, 42))

    with pytest.raises(ValueError):
        world.entity(id=(e.id, 43))

    assert e.alive


def test_create_low_id(world):
    a = world.entity(id="low")
    b = world.entity(id="low")
    c = world.entity()

    assert a.alive
    assert b.alive
    assert a.id != b.id
    assert a.id < c.id
    assert b.id < c.id


@pytest.mark.parametrize("id", (
    (),
    (0, ),
    (0, 0),
    (10000, ),
    (10000, 0, 0),
    (None, 0),
    ("low", 0),
    (10000, None),
    (10000, "foo"),
    [10000, 0],
    2.178e18,
    "foo",
    "low\0",
    0,
    -1,
    2**32,
    (2**32, 0),
    (10000, -1),
    (10000, 65536),
    (10000, 2**32),
))
def test_invalid_id(world, id):
    with pytest.raises((TypeError, ValueError, OverflowError)):
        world.entity(id=id)


def test_kitchen_sink(world):
    a = world.entity("a")
    b = world.entity(
        "b",
        id=(10000, 42),
        parent=a,
        alias="bee",
        symbol="B",
    )

    assert b.id == 10000
    assert b.version == 42
    assert b.alive
    assert b.name == "b"
    assert b.parent == a
    assert b.alias == "bee"
    assert b.symbol == "B"
    assert b.path == "a.b"
    assert world["bee"] == b
    assert world["a", "b"] == b


def test_entity_type(world, entities):
    r, t, e = entities("r", "t", "e")
    initial = e.type

    e.add(t)
    assert e.type == initial | { t }

    e.add((r, t))
    assert e.type == initial | { t, (r,t) }

    e.sub(t)
    assert e.type == initial | { (r,t) }

#
