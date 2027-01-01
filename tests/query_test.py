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

    q = world.query("_, !Module(self|up)") # avoid flecs.Meta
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


def test_query_binding_cross_world(world, other, entities):
    r, t, e = entities("r", "t", "e")
    e.add((r,t))

    q = world.query("(r, $x)")
    with pytest.raises(KeyError):
        q(x=other.entity())

    assert set(q(x=t)) == { e }


def test_query_binding_deleted(world, entities):
    r, s, t, e = entities("r", "s", "t", "e")
    e.add((r,s))

    q = world.query("(r, $x)")
    t.delete()

    with pytest.raises(KeyError):
        q(x=t)

    assert set(q(x=s)) == { e }


def test_query_binding_independence(world, entities):
    r, s, t, a, b, c = entities("r", "s", "t", "a", "b", "c")

    a.add((r,s))
    b.add((r,t))
    c.add((r,s))
    c.add((r,t))

    q = world.query("(r, $x)")

    i = q(x=s)
    j = q(x=t)

    x_i = { next(i) }
    x_j = { next(j) }

    assert i["x"] == s
    assert j["x"] == t

    assert set(q()) == { a, b, c }

    x_i.add(next(i))
    x_j.add(next(j))

    assert x_i == { a, c }
    assert x_j == { b, c }

    with pytest.raises(StopIteration):
        next(j)

    with pytest.raises(StopIteration):
        next(i)


def test_contains_none(world, query_all):
    with pytest.raises(TypeError):
        None in query_all


def test_contains_negative(world, query_all):
    with pytest.raises(ValueError):
        -1 in query_all


def test_contains_string(world, query_all):
    assert "foo" not in query_all


def test_contains_world(world, query_all):
    with pytest.raises(TypeError):
        world in query_all


def test_contains_id(world, query_all):
    assert world.entity().id in query_all


@pytest.mark.parametrize("query,vars", {
    "(r, $x), (s, $y)": { "x", "y" },
    "(r, $x), (s, $x)": { "x" },
    "(r, $_x)": set(),
    "($this, $_x)": { "this" },
}.items())
def test_query_vars(world, entities, query, vars):
    r, s = entities("r", "s")

    q = world.query(query)
    assert isinstance(q.vars, tuple)
    assert set(q.vars) == vars


def test_query_bindings(world, entities):
    r, s, t = entities("r", "s", "t")
    a, b, c = entities("a", "b", "c")

    a.add((r,s))
    b.add((r,t))
    c.add((r,s))
    c.add((r,t))

    q = world.query("(r, $x)")

    assert set(q()) == { a, b, c }
    assert set(q(x=s)) == { a, c }
    assert set(q(x=t)) == { b, c }
    assert set(q(this=a)) == { a }

    assert set(q(x=s, this=a)) == { a }
    assert not set(q(x=t, this=a))

    assert set(q) == { a, b, c }


def test_query_binding_lookup(world, entities):
    r, t, e = entities("r", "a.t", "e")
    e.add((r,t))

    q = world.query("(r, $x)")

    for value in (t, t.id, "a.t", ("a", "t")):
        assert set(q(x=value)) == { e }


def test_query_binding_errors(world, entities):
    r, t = entities("r", "t")
    q = world.query("(r, $x)")

    with pytest.raises(TypeError):
        q(t)

    with pytest.raises(KeyError):
        q(y=t)

    with pytest.raises(KeyError):
        q(x="q")


def test_reentrancy(query_all):
    for e in query_all:
        print(e)

    it = iter(query_all)
    it.batch(lambda *fields: list(it))

#
