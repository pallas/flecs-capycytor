# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_expression(world):
    q = world.query("*")
    assert str(q) == str(world.query(str(q)))
    assert len(q) > 0


def test_counting(world, entities):
    q = world.query("_")
    baseline = set(q)

    assert len(q) == len(baseline)

    xs = a, b, c, d = entities("alpha", "beta", "gamma", "dave")

    assert len(q) == len(baseline) + len(xs)
    assert set(q) == baseline | set(xs)


def test_contains(world, entities):
    q = world.query('$this == "veritas", !Disabled')
    v, m = entities("veritas", "mendacium")

    assert v in q
    assert m not in q

    v.enabled = False
    assert v not in q

    v.enabled = True
    assert v in q

    v.delete()
    assert v not in q


def test_lifetimes(world):
    assert set(iter(world.query("_"))) == set(world.query("_"))


def test_concurrency(world):
    from collections import Counter
    from itertools import product

    q = world.query("_")
    matches = set(q)
    assert matches

    assert Counter(
        (x, y, z)
        for x in q
        for y in q
        for z in q
    ) == Counter(product(matches, repeat=3))


def test_exhaustion(world):
    q = world.query("_")
    i = iter(q)

    assert set(i) # full
    assert not set(i) # empty

    with pytest.raises(StopIteration):
        next(i)


def test_empty_nest(world):
    q = world.query("(ChildOf, Name)")

    assert not q
    assert len(q) == 0
    assert not set(q)


def test_invalidation(world):
    with pytest.raises(ValueError):
        world.query("&&&")


def test_ayn_rand(world):
    q = world.query("_")
    i = iter(q)

    assert iter(i) is i
    assert iter(q) is not i


def test_orphaned(world):
    q = world.query("_")
    assert q

    i = iter(q)
    assert i

    world.__exit__()
    with pytest.raises(ReferenceError):
        bool(q)

    with pytest.raises(ReferenceError):
        next(i)


def test_abandonment(world):
    q = world.query("_")
    matches = set(q)

    i = iter(q)
    assert next(i) in matches
    del i

    assert set(q) == matches


def test_plan(world, entities):
    entities("Foo")
    q = world.query("$this == Foo")
    assert q.plan


def test_cross_world(world, other):
    a = world.entity()
    b = other.entity(id=a.id)
    q = world.query("_")

    assert a in q
    assert b not in q


@pytest.mark.parametrize("operand", (
    lambda _: None,
    lambda _: -1,
    lambda _: "foo",
    lambda world: world,
    lambda world: world.entity().id,
))
def test_bad_operand(world, operand):
    q = world.query("_")
    x = operand(world)
    with pytest.raises(TypeError):
        x in q

#
