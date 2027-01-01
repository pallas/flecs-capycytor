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
        (a, (r.pair(s),)),
        (a, (r.pair(t),)),
        (b, (r.pair(s),)),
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


def test_iter_vars(world, entities):
    r, s, t, a, b = entities("r", "s", "t", "a", "b")

    a.add((r,s))
    a.add((r,t))
    b.add((r,s))

    it = iter(world.query("(r, $x)"))

    assert { (e, it["x"]) for e in it } == {
        (a,s),
        (a,t),
        (b,s),
    }


def test_iter_this_var(world, entities):
    t, a, b = entities("t", "a", "b")

    a.add(t)
    b.add(t)

    it = iter(world.query("t"))

    for e in it:
        assert it["this"] == e


def test_iter_optional_vars(world, entities):
    r, s, t, a, b = entities("r", "s", "t", "a", "b")

    a.add(r)
    b.add(r)
    b.add((s,t))

    it = iter(world.query("r, ?(s, $x)"))

    assert { (e, it["x"]) for e in it } == {
        (a,None),
        (b,t),
    }


def test_iter_bound_vars(world, entities):
    r, s, t, e = entities("r", "s", "t", "e")

    e.add((r,s))
    e.add((r,t))

    it = world.query("(r, $x)")(x=t)

    assert next(it) == e
    assert it["x"] == t

    with pytest.raises(StopIteration):
        next(it)


def test_iter_var_errors(world, entities):
    r, t, e = entities("r", "t", "e")
    e.add((r,t))

    it = iter(world.query("(r, $_x)"))

    with pytest.raises(ValueError):
        it["this"]

    assert next(it) == e

    with pytest.raises(KeyError):
        it["missing"]

    with pytest.raises(KeyError):
        it["_x"]

    with pytest.raises(TypeError):
        it[0]

    with pytest.raises(StopIteration):
        next(it)

    with pytest.raises(ValueError):
        it["this"]


def test_iter_anātman(world, entities):
    r, s, t, a, b = entities("r", "s", "t", "a", "b")

    a.add((r,s))
    a.add((r,t))
    b.add((r,s))

    q = world.query("r($x, $y)")
    it = iter(q)
    assert len(q) == 3

    seen = set()
    for e in it:
        assert e is None
        assert it.entity is None
        assert it.ids == (r.pair(it["y"]),)
        assert it.sources == (it["x"],)
        seen.add((it["x"], it["y"]))
        with pytest.raises(KeyError):
            it["this"]

    assert seen == {
        (a,s),
        (a,t),
        (b,s),
    }


def test_iter_anātman_binding(world, entities):
    r, s, t, a, b = entities("r", "s", "t", "a", "b")

    a.add((r,s))
    a.add((r,t))
    b.add((r,s))

    q = world.query("r($x, $y)")

    it = q(y=s)
    assert { (it["x"], it["y"]) for _ in it } == {
        (a,s),
        (b,s),
    }


    it = q(x=a, y=t)
    assert next(it) is None
    assert it["x"] == a
    assert it["y"] == t

    with pytest.raises(StopIteration):
        next(it)

    assert not list(q(x=b, y=t))

    with pytest.raises(KeyError):
        q(this=a)


def test_iter_factcheck(world, entities):
    r, a, b = entities("r", "a", "b")

    q = world.query("r(a)")
    assert not q
    assert len(q) == 0
    assert not list(q)

    a.add(r)
    assert q
    assert len(q) == 1
    assert list(q) == [ None ]

    it = iter(q)
    assert next(it) is None
    assert it.entity is None
    assert it.ids == (r,)
    assert it.sources == (a,)

    with pytest.raises(StopIteration):
        next(it)

    a.sub(r)
    assert not q
    assert len(q) == 0
    assert not list(q)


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
