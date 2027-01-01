# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

@pytest.mark.parametrize("as_iterable", (list, tuple, iter))
def test_components_accepts_iterables(world, entities, as_iterable):
    tag, rel, tar = entities("Tag", "Relation", "Target")
    pair = rel.pair(tar)
    e = world.entity(components=as_iterable(("Tag", pair)))

    assert e.type == { tag, pair }


def test_components_accepts_empty_iterable(world):
    assert not world.entity(components=iter(())).type


def test_components_are_added_between_yields(world, entities):
    first, second = entities("First", "Second")

    def components():
        e = world["New"]

        assert not e.has(first)
        assert not e.has(second)

        yield first

        assert e.has(first)
        assert not e.has(second)

        yield second

        assert e.has(first)
        assert e.has(second)

    e = world.entity("New", components=components())
    assert e.has(first)
    assert e.has(second)


@pytest.mark.parametrize("make_components, error", (
    (lambda tag: 42, TypeError),
    (lambda tag: [tag, ...], ValueError),
    (lambda tag: [tag, "MissingTag"], ValueError),
))
def test_components_invalid_input_removes_entity(world, entities, make_components, error):
    tag, = entities("Tag")

    with pytest.raises(error):
        world.entity(
            "Broken", alias="broken_alias", id=10000,
            components=make_components(tag),
        )

    assert "Broken" not in world
    assert "broken_alias" not in world
    assert 10000 not in world
    assert not set(world.each(tag))


def test_components_iteration_error_removes_entity(world, entities):
    tag, = entities("Tag")

    def components():
        yield tag
        raise RuntimeError("iteration failed")

    with pytest.raises(RuntimeError, match="iteration failed"):
        world.entity("Broken", components=components())

    assert "Broken" not in world
    assert not set(world.each(tag))


def test_components_get_iter_error(world):
    class BrokenIterable:
        def __iter__(self):
            raise RuntimeError("could not start iteration")

    with pytest.raises(RuntimeError, match="could not start iteration"):
        world.entity("Broken", components=BrokenIterable())

    assert "Broken" not in world


def test_components_stops_after_invalid_item(world, entities):
    tag, = entities("Tag")
    items = iter((tag, ..., tag))

    with pytest.raises(ValueError):
        world.entity("Broken", components=items)

    assert next(items) is tag
    assert "Broken" not in world

#
