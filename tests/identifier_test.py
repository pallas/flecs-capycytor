# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_name(world):
    e = world.entity()
    assert e.name is None
    assert "x" not in world

    e.name = "x"
    assert e.name == "x"
    assert "x" in world
    assert world["x"] == e

    del e.name
    assert e.alive
    assert e.name is None
    assert "x" not in world


def test_name_collision(world, entities):
    a, b = entities("a", "b")

    with pytest.raises(ValueError):
        b.name = "a"

    with pytest.raises(ValueError):
        world.entity(name="a")

    assert a.name == "a"
    assert b.name == "b"

    a.clear()
    b.name = "a"
    assert b.name == "a"
    assert world.entity(name="b").name == "b"


def test_distinct_path_name(entities):
    a, a_b, b = entities("a", "a.b", "b")

    assert a_b.name == b.name
    assert a_b != b
    assert a_b.parent == a
    assert b.parent is None

    with pytest.raises(ValueError):
        b.parent = a

    assert b.parent is None

    with pytest.raises(ValueError):
        del a_b.parent

    assert a_b.parent == a


def test_alias(world):
    e = world.entity()
    assert e.alias is None

    e.alias = "x"
    assert e.alias == "x"
    assert "x" in world
    assert world["x"] == e

    del e.alias
    assert e.alias is None
    assert "x" not in world


def test_alias_collision(world, entities):
    a, b = entities("a", "b")
    a.alias = a.name
    b.alias = b.name

    with pytest.raises(ValueError):
        b.alias = "a"

    with pytest.raises(ValueError):
        world.entity(alias="a")

    assert a.alias == "a"
    assert b.alias == "b"

    a.clear()
    b.alias = "a"
    assert b.alias == "a"
    assert world.entity(alias="b").alias == "b"


def test_symbol(world):
    e = world.entity()
    assert e.symbol is None
    assert "x" not in world

    e.symbol = "x"
    assert e.symbol == "x"
    assert "x" not in world

    del e.symbol
    assert e.alive
    assert e.symbol is None
    assert "x" not in world


def test_symbol_collision(world, entities):
    a, b = entities("a", "b")

    a.symbol = a.name
    b.symbol = b.name

    with pytest.raises(ValueError):
        b.symbol = "a"

    with pytest.raises(ValueError):
        world.entity(symbol="a")

    assert a.symbol == "a"
    assert b.symbol == "b"

    a.clear()
    b.symbol = "a"
    assert b.symbol == "a"
    assert world.entity(symbol="b").symbol == "b"


def test_lookup_preference(world):
    a = world.entity(alias="x")
    b = world.entity(name="x")
    c = world.entity(symbol="x")

    assert "x" in world
    assert world["x"] == a
    assert world[("x",)] == b

    del a.alias
    assert "x" in world
    assert world["x"] == b

    del b.name
    assert "x" not in world


@pytest.mark.parametrize("attr", (
    "name",
    "alias",
    "symbol",
))
def test_replacement(world, attr):
    x = world.entity()
    y = world.entity()

    setattr(x, attr, "Y")
    setattr(x, attr, "X")
    setattr(x, attr, "X")
    setattr(y, attr, "Y")

    assert getattr(x, attr) == "X"
    assert getattr(y, attr) == "Y"


@pytest.mark.parametrize("attr", (
    "name",
    "alias",
    "symbol",
))
@pytest.mark.parametrize("value", (
    "françois",
    "日本語",
    "🐍",
))
def test_unicode(world, attr, value):
    e = world.entity()
    assert getattr(e, attr) is None
    setattr(e, attr, value)
    assert getattr(e, attr) == value

#
