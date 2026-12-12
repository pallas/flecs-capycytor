# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
import flecs_capycytor as fc

def test_wildcard_query():
    with fc.World() as world:
        s = str(q := world.query("*"))
        assert s == str(world.query(s))
        assert len(q) > 0

def test_entity_query():
    with fc.World() as world:
        q = world.query("_")
        assert len(q) == len(list(iter(q)))

        names = ("alpha", "beta", "gamma", "dave")
        before = len(q);
        for name in names:
            world.entity().name = name
        after = len(q);
        assert after == before + len(names)

        entities = list(q)
        for name in names:
            assert any(
                name == entity.name
                for entity in entities
            )

        assert not any(
            "aleph" == entity.name
            for entity in entities
        )

        assert len(q) == len(list(q)) == len(list(iter(q)))

def test_membership_query():
    with fc.World() as world:
        q = world.query('$this == "veritas", !Disabled')
        world.entity().name = "veritas"
        world.entity().name = "mendacium"

        print([e.name for e in q])
        print(world["veritas"] in q)
        print(world["mendacium"] in q)

        assert world["veritas"] in q
        assert world["mendacium"] not in q

        v = world["veritas"]

        v.enabled = False
        assert not v.enabled
        print([e.name for e in q])
        assert v not in q

        v.enabled = True
        assert v.enabled
        print([e.name for e in q])
        assert v in q

        v.delete()
        assert v not in q

def test_nested_query_iterator():
    with fc.World() as world:
        q = world.query("_")
        for x in (i := iter(q)):
            for y in iter(q):
                for z in iter(q):
                    pass

def test_query_iterator_stop():
    with fc.World() as world:
        q = world.query("_")
        for x in (i := iter(q)):
            pass

        with pytest.raises(StopIteration):
            next(i)

def test_empty_query():
    with fc.World() as world:
        q = world.query("(ChildOf, Name)")
        assert not q
        assert len(q) == 0
        assert list(q) == []

def test_invalid_query():
    with fc.World() as world:
        with pytest.raises(ValueError):
            world.query("&&&")

def test_randian_query_iterator():
    with fc.World() as world:
        i = iter(world.query("_"))
        assert iter(i) is i

def test_dangling_query():
    with fc.World() as world:
        i = world.query("_")
        with pytest.raises(AssertionError):
            assert not i
    with pytest.raises(ReferenceError):
        assert not i

def test_query_plan():
    with fc.World() as world:
        world.entity().name = "Foo"
        q = world.query("$this == Foo")
        print(q.plan)
#
