# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_create(world, entities):
    xs = a, a_b, a_c, d, a_c_e = entities("a", "a.b", "a.c", "d", "a.c.e")
    assert all(x in world for x in xs)


def test_contains(entities):
    xs = a, a_b, a_c, d, a_c_e = entities("a", "a.b", "a.c", "d", "a.c.e")

    from itertools import product
    assert tuple(x in y for x, y in product(xs, repeat=2)) == (
        0, 0, 0, 0, 0,
        1, 0, 0, 0, 0,
        1, 0, 0, 0, 0,
        0, 0, 0, 0, 0,
        0, 0, 1, 0, 0,
    )


def test_iter(world, entities):
    initial = set(world)
    xs = a, a_b, a_c, d, a_c_e = entities("a", "a.b", "a.c", "d", "a.c.e")

    assert set(a) == { a_b, a_c }
    assert not set(a_b)
    assert set(a_c) == { a_c_e }
    assert not set(d)
    assert not set(a_c_e)

    assert set(world) == initial | { a, d }


def test_parenthood(world, entities):
    a, b = entities("a", "b")
    assert a.parent is None
    assert b.parent is None

    b.parent = a
    assert b.parent == a
    assert b in a
    assert a["b"] == b
    assert b.path == "a.b"
    assert world[b.path] == b

    del b.parent
    assert b.parent is None
    assert b not in a
    assert b.path == "b"
    assert world[b.path] == b


def test_bad_parent(world):
    e = world.entity()

    with pytest.raises(TypeError):
        e.parent = world

    assert e.parent is None


def test_cyclic_parent(entities):
    xs = a, b, c = entities("a", "a.b", "a.b.c")

    for x in xs:
        with pytest.raises(ValueError):
            a.parent = x


def test_path_walk(world, entities):
    xs = a, a_b, a_b_c = entities("a", "a.b", "a.b.c")

    assert a_b in a
    assert a_b_c in a_b
    assert a_b_c.path == "a.b.c"

    assert ("b", "c",) in a
    assert a["b", "c"] == a_b_c

    assert "c" not in a
    assert a_b_c not in a

    assert world[a_b_c.path] == a_b_c
    assert world[a_b_c.path.split(".")] == a_b_c
    assert world[a.name][a_b.name][a_b_c.name] == a_b_c


def test_reparent(world, entities):
    xs = a, a_b, a_b_c, d = entities("a", "a.b", "a.b.c", "d")

    assert a_b in a
    assert a_b_c in a_b
    assert a_b not in d
    assert a_b_c.path == "a.b.c"
    assert world[a_b_c.path] == a_b_c

    a_b.parent = d
    assert a_b not in a
    assert a_b_c in a_b
    assert a_b in d
    assert a_b_c.path == "d.b.c"
    assert a_b_c.path in world
    assert world[a_b_c.path] == a_b_c
    assert "a.b.c" not in world


def test_deparenting(world, entities):
    xs = a, a_b = entities("a", "a.b")
    a_b.parent = None

    assert a_b.parent is None
    assert a_b.path == "b"
    assert world["b"] == a_b
    assert "b" not in a
    assert a_b not in a


def test_rename(world, entities):
    xs = a, a_b, a_b_c = entities("a", "a.b", "a.b.c")

    assert a_b in a
    assert a_b_c in a_b
    assert a_b_c.path == "a.b.c"
    assert world[a_b_c.path] == a_b_c

    a_b.name = "x"
    assert a_b in a
    assert a_b_c in a_b
    assert a_b_c.path == "a.x.c"
    assert world[a_b_c.path] == a_b_c
    assert "a.b.c" not in world


def test_rename_collision(world, entities):
    xs = a, a_b, a_c = entities("a", "a.b", "a.c")

    assert a_b in a
    assert a_c in a

    with pytest.raises(ValueError):
        a_c.name = "b"

    assert a_c.name == "c"

    del a_b.name
    a_c.name = "b"
    assert a_c.path == "a.b"
    assert world[a_c.path] == a_c
    assert "a.c" not in world


def test_reparent_collision(entities):
    a, a_b, d, d_b = entities("a", "a.b", "d", "d.b")

    with pytest.raises(ValueError):
        d_b.parent = a

    with pytest.raises(ValueError):
        d_b.parent = a.name

    with pytest.raises(ValueError):
        d_b.parent = a.id

    assert a_b.parent == a
    assert a_b.path == "a.b"

    assert d_b.parent == d
    assert d_b.path == "d.b"

    del a_b.name
    d_b.parent = a
    assert d_b.parent == a
    assert d_b.path == "a.b"


def test_deparent_collision(world, entities):
    a, a_b, b = entities("a", "a.b", "b")

    with pytest.raises(ValueError):
        a_b.parent = None

    assert a_b.parent == a
    assert world["b"] == b


def test_reroot_collision(entities):
    a, a_b, b = entities("a", "a.b", "b")

    with pytest.raises(ValueError):
        del a_b.parent

    assert a_b.parent == a
    assert a_b.path == "a.b"

    del b.name
    del a_b.parent
    assert a_b.parent is None
    assert a_b.path == "b"


def test_cascade_delete(world, entities):
    a, a_b, a_b_c, a_d = entities("a", "a.b", "a.b.c", "a.d")

    assert world[a_b_c.path] == a_b_c
    a_b.delete()
    assert not a_b.valid
    assert not a_b_c.valid
    assert set(a) == { a_d }


@pytest.mark.parametrize("key", (
    "missing",
    "a.missing",
    ("missing",),
    ("a", "missing",),
))
def test_missing(world, entities, key):
    entities("a", "a.b")

    assert key not in world
    with pytest.raises(KeyError):
        world[key]


@pytest.mark.parametrize("key", (
    "missing",
    ("missing",),
    ("b", "missing",),
))
def test_relativity(world, entities, key):
    xs = a, b = entities("a", "a.b")

    assert key not in a
    with pytest.raises(KeyError):
        a[key]


def test_scope(world, entities):
    a, = entities("a")
    world.scope = a
    assert world.scope == a

    b = world.entity("b")
    assert b.parent == a
    assert b.path == "a.b"

    c = world.entity(name="c", parent=None)
    assert c.parent is None


def test_parenting(world):
    a = world.entity("a")
    b = world.entity("b", parent=a)
    c = world.entity("c", parent=b)
    assert c.path == "a.b.c"
    assert world["a","b","c"] == c

    with pytest.raises(ValueError):
        world.entity("b", parent=a)


def test_parent_entity(world):
    parent = world.entity("parent")
    child = world.entity("child", parent=parent);

    assert child.parent == parent
    assert not child.own("capycytor.PreferChildOf")
    assert (world["flecs.core.ChildOf"], parent) not in child.type
    assert child.own("flecs.core.Parent")

    child.parent = other = world.entity("other")
    assert not child.own("capycytor.PreferChildOf")
    assert (world["flecs.core.ChildOf"], other) not in child.type
    assert child.own("flecs.core.Parent")


def test_childof_entity(world):
    parent = world.entity("parent")
    child = world.entity("child", childof=parent);

    assert child.parent == parent
    assert child.own("capycytor.PreferChildOf")
    assert (world["flecs.core.ChildOf"], parent) in child.type
    assert not child.own("flecs.core.Parent")

    child.parent = other = world.entity("other")
    assert child.own("capycytor.PreferChildOf")
    assert (world["flecs.core.ChildOf"], other) in child.type
    assert not child.own("flecs.core.Parent")


def test_childof_preference_toggle(world, entities):
    parent = world["flecs.core.Parent"]
    childof = world["flecs.core.ChildOf"]

    prefer_childof = world["capycytor.PreferChildOf"]


    xs = a, a_b = entities("a", "a.b")

    assert a.parent is None
    assert not a.own(prefer_childof)

    assert a_b.parent == a
    assert not a_b.own(prefer_childof)
    assert a_b.own(parent)
    assert (childof, a) not in a_b.type

    a_b.add(prefer_childof)
    assert a_b.parent == a
    assert a_b.own(prefer_childof)
    assert not a_b.own(parent)
    assert (childof, a) in a_b.type

    a_b.sub(prefer_childof)
    assert a_b.parent == a
    assert not a_b.own(prefer_childof)
    assert a_b.own(parent)
    assert (childof, a) not in a_b.type

#
