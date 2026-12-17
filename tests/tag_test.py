# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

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
    "tag"
))
def test_invalid_tag(world, tag):
    with pytest.raises((ValueError, TypeError)):
        world.entity().add(tag)

    with pytest.raises((ValueError, TypeError)):
        world.entity().add((tag, world.entity()))

    with pytest.raises((ValueError, TypeError)):
        world.entity().add((world.entity(), tag))

#
