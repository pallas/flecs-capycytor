# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

def test_iter_entity(world, entities):
    t, = entities("t")
    xs = a, b, c = entities("a", "b", "c")

    for x in xs:
        x.add(t)

    it = iter(world.query("t"))

    seen = set()
    for e in it:
        assert it.entity == e
        assert it.ids == (t,)
        seen.add(e)

    assert seen == set(xs)


def test_iter_ids(world, entities):
    r, s, t = entities("r", "s", "t")
    a, b = entities("a", "b")

    a.add((r,s))
    a.add((r,t))
    b.add((r,s))

    it = iter(world.query("(r, *)"))
    assert { (e, it.ids) for e in it } == {
        (a, ((r,s),)),
        (a, ((r,t),)),
        (b, ((r,s),)),
    }


def test_iter_multiple_ids(world, entities):
    s, t, e = entities("s", "t", "e")

    e.add(s)
    e.add(t)

    it = iter(world.query("s, t"))
    assert next(it) == e
    assert it.entity == e
    assert it.ids == (s,t)


def test_iter_sources(world, entities):
    s, t, a, b = entities("s", "t", "a", "b") # do not actually

    a.add(s)
    b.add(t)

    it = iter(world.query("s, t(b)"))
    assert next(it) == a
    assert it.sources == (a,b)


def test_iter_optional_sources(world, entities):
    s, t, a, b = entities("s", "t", "a", "b") # do not actually

    a.add(s)
    b.add(s)
    b.add(t)

    it = iter(world.query("s, ?t"))

    assert { (e, it.sources) for e in it } == {
        (a, (a,None)),
        (b, (b,b)),
    }


def test_iter_this_source(world, entities):
    s, t, e = entities("s", "t", "e")

    e.add(s)
    e.add(t)

    it = iter(world.query("s, t"))
    assert next(it) == e

    a,b = it.sources
    assert a == e
    assert a is b


@pytest.mark.parametrize("attr", ("ids", "entity", "sources"))
def test_iter_getter_state(world, entities, attr):
    t, e = entities("t", "e")
    e.add(t)

    it = iter(world.query("t"))
    assert it

    with pytest.raises(ValueError):
        getattr(it, attr)

    assert next(it) == e

    with pytest.raises(StopIteration):
        next(it)

    with pytest.raises(ValueError):
        getattr(it, attr)

#
