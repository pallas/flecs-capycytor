# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
from random import randint

def test_tag(world):
    t = world.entity()

    e = world.entity()
    assert not e.has(t)

    for i in range(2):
        e.add(t)
        assert e.has(t)
        assert e.has(...)

    for i in range(2):
        e.sub(t)
        assert not e.has(t)


def test_pair(world):
    r = world.entity()
    t = world.entity()

    e = world.entity()
    assert not e.has((r,t))

    for i in range(2):
        e.add((r,t))
        assert e.has((r,t))
        assert not e.has(r)
        assert not e.has(t)
        assert not e.has((t, r))

    for i in range(2):
        e.sub((r,t))
        assert not e.has((r, t))


def test_wildcards(world):
    r = world.entity()
    s = world.entity()
    t = world.entity()

    e = world.entity()
    e.add((r,s))
    e.add((r,t))
    e.add((s,t))

    from itertools import product
    for p in product((r,...,None),(t,...,None)):
        assert e.has(p)

    e.sub((r, ...))
    assert e.has((s, t))
    for p in product((r,),(s,t,...,None)):
        assert not e.has(p)

    e.sub((..., t))
    assert not e.has((..., t))
    assert not e.has((..., ...))


@pytest.mark.parametrize("tag", (
    None,
    ...,
    "tag",
))
def test_invalid_tag(world, tag):
    with pytest.raises(ValueError):
        world.entity().add(tag)

    with pytest.raises(ValueError):
        world.entity().add((tag, world.entity()))

    with pytest.raises(ValueError):
        world.entity().add((world.entity(), tag))


def test_world_each_tag(world, entities):
    t, = entities("t")
    a, a_b, a_c, d = entities("a", "a.b", "a.c", "d")

    assert not set(world.each(t))

    a.add(t)
    a_b.add(t)
    a_c.add(t)

    assert set(world.each(t)) == { a, a_b, a_c }

    a_b.sub(t)
    assert set(world.each(t)) == { a, a_c }


def test_world_each_pair(world, entities):
    r, s, t = entities("r", "s", "t")
    a, b = entities("a", "b")

    a.add((r,t))
    b.add((r,s))

    assert set(world.each((r, t))) == { a }
    assert set(world.each((..., t))) == { a }

    assert set(world.each((r, s))) == { b }
    assert set(world.each((..., s))) == { b }

    assert set(world.each((r, ...))) == { a, b }


def test_id_names_paths_and_aliases(world, entities):
    relation, _, target = entities("MemberOf", "Teams", "Teams.Blue")
    target.alias = "BlueTeam"
    e = world.entity()

    e.add("Teams.Blue")
    assert e.has(target)
    assert e.has("BlueTeam")
    assert set(world.each("BlueTeam")) == { e }
    e.sub("BlueTeam")
    assert not e.has(target)

    e.add("(MemberOf, Teams.Blue)")
    assert e.has((relation, target))
    assert e.has(("MemberOf", target.id))
    assert e.has("(MemberOf, BlueTeam)")
    assert set(world.each("(MemberOf, *)")) == { e }
    e.sub((relation.id, "BlueTeam"))
    assert not e.has((relation, target))


def test_id_index_resolves_current_generation(world):
    number = 10000

    class Index:
        def __index__(self):
            return number

    e = world.entity()
    stale = world.entity(id=number)
    stale.delete()
    index = Index()

    with pytest.raises(ReferenceError):
        e.add(index)

    tag = world.entity(id=number)
    assert tag.version != stale.version
    with pytest.raises(ReferenceError):
        e.add(stale)

    e.add(index)
    assert e.has(tag)
    assert e.has(number)
    assert set(world.each(index)) == { e }


@pytest.mark.parametrize("value, error", (
    (0, ReferenceError),
    (-1, ValueError),
    (2**32, OverflowError),
    (1.0, TypeError),
    ("MissingTag", ValueError),
    ("(", ValueError),
    ("Tag\0Suffix", ValueError),
    ("\ud800", UnicodeEncodeError),
    ("Tag, Rel", ValueError),
    ((), ValueError),
    (("Tag",), ValueError),
    (("Tag", "Rel", "Tag"), ValueError),
    (("(Rel, Tag)", "Tag"), ValueError),
    (("Rel", "(Rel, Tag)"), ValueError),
    (("toggle | Tag", "Tag"), ValueError),
    (("Rel", "toggle | Tag"), ValueError),
    (("auto_override | Tag", "Tag"), ValueError),
    (("Rel", "auto_override | Tag"), ValueError),
))
def test_invalid_id(world, entities, value, error):
    entities("Tag", "Rel")
    e = world.entity()

    with pytest.raises(error):
        e.add(value)

    assert not e.type


@pytest.mark.parametrize("pattern, equivalent", (
    ("*", ...),
    ("_", None),
    ("(Rel, *)", ("Rel", ...)),
    ("(Rel, _)", ("Rel", None)),
))
def test_id_string_patterns(world, entities, pattern, equivalent):
    relation, target = entities("Rel", "Target")
    e = world.entity()
    e.add(relation)
    e.add((relation, target))

    assert e.has(pattern) == e.has(equivalent)
    with pytest.raises(ValueError):
        e.add(pattern)


@pytest.mark.parametrize("literal", (0, 42, 2**32 - 1))
def test_literal_value(world, entities, literal):
    tag, foo = entities("Tag", "foo")
    pair = tag.value(literal)

    assert not foo.has(pair)
    assert pair not in foo.type

    foo.add(pair)
    assert foo.has(pair)
    assert pair in foo.type
    assert not foo.has(tag.value(1))

    it = iter(world.query("(Tag, *)"))
    assert next(it) == foo
    assert it.ids == (pair,)
    assert it.ids[0].relation == tag
    assert it.ids[0].value == literal
    assert not list(it)

    foo.sub(pair)
    assert not foo.has(pair)
    assert pair not in foo.type


def test_value_and_entity_coexistence(world, entities):
    tag, target, foo = entities("tag", "target", "foo")

    entity_pair = tag.pair(target)
    value_pair = tag.value(target.id)

    initial = foo.type

    assert not foo.has(entity_pair)
    assert not foo.has(value_pair)
    assert foo.type == initial

    foo.add(entity_pair)
    assert foo.has(entity_pair)
    assert not foo.has(value_pair)
    assert foo.type == initial | { entity_pair, }

    foo.add(value_pair)
    assert foo.has(entity_pair)
    assert foo.has(value_pair)
    assert foo.type == initial | { entity_pair, value_pair, }

    foo.sub(entity_pair)
    assert not foo.has(entity_pair)
    assert foo.has(value_pair)
    assert foo.type == initial | { value_pair, }

    foo.sub(value_pair)
    assert not foo.has(entity_pair)
    assert not foo.has(value_pair)
    assert foo.type == initial


def test_value_lifetime(world):
    foo = world.entity("foo")

    old = world.entity("tag").value(42)
    assert not foo.has(old)

    foo.add(old)
    assert foo.has(old)

    old.relation.delete()
    assert not foo.has(old)

    new = world.entity("tag", id=old.relation.id).value(42)
    assert old.relation.id == new.relation.id
    assert old.relation.version != new.relation.version
    assert not foo.has(old)
    assert not foo.has(new)

    foo.add(new)
    assert not foo.has(old)
    assert foo.has(new)


def test_value_tags(world, entities):
    tag, foo = entities("tag", "foo")

    values = {
        randint(0,255)
        for _ in range(10)
    }

    for value in values:
        foo.add(tag.value(value))

    assert foo.values(tag) == values == foo.values("tag")

#
