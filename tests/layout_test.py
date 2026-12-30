# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
import numpy as np
from random import random, choice
from struct import pack, unpack, calcsize
from ctypes import sizeof, alignment, Structure
from ctypes import c_float, c_double, c_uint8, c_int32, c_uint64
from itertools import chain, combinations

@pytest.mark.parametrize("layout", (
    (8, 4),
    (8, 8),
    (12, 4),
))
def test_component_layout(world, layout):
    component = world.entity("Data", layout=layout)
    assert component.layout == layout

    entity = world.entity(components=[component])
    assert entity.has(component)


@pytest.mark.parametrize("layout", (
    (8, 0),
    (0, 4),
    (12, 3),
    (10, 4),
))
def test_invalid_component_layout(world, layout):
    with pytest.raises(ValueError):
        world.entity("Invalid", layout=layout)

    assert "Invalid" not in world


@pytest.mark.parametrize("struct", (
    ("fff", 1, 2, 3),
    ("ddd", 1.25, -2.5, 3.75),
    ("b", -128),
    ("B", 255),
    ("hH", -32768, 65535),
    ("iI", -2147483648, 4294967295),
    ("qQ", -(2**63), 2**64 - 1),
    ("?i", True, -42),
    ("bdb0d", 1, 2.5, 3),
    ("<bdb", 1, 2.5, 3),
    (">If", 0xDEADBEEF, 1.5),
    ("8s", b"abc\0def\0"),
    ("256s", bytes(range(256))),
))
def test_get_set_struct(world, struct):
    format, *values = struct
    data = world.entity("Data", layout=(calcsize(format), 1))

    a = world.entity("a", components=[data])
    a.set(data, (packed:=pack(format, *values)))

    assert a.get(data) == packed
    assert unpack(format, a.get(data)) == tuple(values)

@pytest.mark.parametrize("format", (
    "fff", "ddd", "b", "B", "hH", "iI", "qQ",
    "?i", "bdb0d", "<bdb", ">If", "8s", "256s",
))
def test_format(world, format):
    size = calcsize(format)
    data = world.entity("Data", layout=format)
    assert data.layout == (size, 1)
    assert data.format == format

@pytest.mark.parametrize("fields, values", (
    ((c_float, c_float, c_float), (1, 2, 3)),
    ((c_double, c_double), (1.25, -2.5)),
    ((c_uint8, c_double, c_uint8), (255, 2.5, 42)),
    ((c_int32, c_uint64), (-42, 2**64 - 1)),
))
def test_get_set_ctypes(world, fields, values):
    class Data(Structure):
        _fields_ = tuple(
            (f"f{i}", field)
            for i, field in enumerate(fields)
        )

    data = world.entity("Data", layout=(sizeof(Data), alignment(Data)))

    a = world.entity("a")
    assert not a.has(data)

    before = Data(*values)
    a.set(data, before)
    assert a.has(data)
    assert a.get(data) == bytes(before)

    after = Data.from_buffer_copy(a.get(data))
    assert tuple(
        getattr(after, name)
        for name, _ in Data._fields_
    ) == values


def test_inherited_data(world, entities):
    isa = world["flecs.core.IsA"]
    inherit = world["flecs.core.Inherit"]
    on_instantiate = world["flecs.core.OnInstantiate"]

    data = world.entity("Data", layout=(4, 4))
    data.add((on_instantiate, inherit))

    parent, child = entities("parent", "child")

    parent.set(data, b"abcd")

    child.add((isa, parent))

    assert child.has(data)
    assert data not in child.type
    assert child.get(data) == b"abcd"

    parent.set(data, b"1234")
    assert child.get(data) == b"1234"

    child.set(data, b"ijkl")
    assert data in child.type
    assert child.get(data) == b"ijkl"
    assert parent.get(data) == b"1234"

    child.sub(data)
    assert data not in child.type
    assert child.has(data)
    assert child.get(data) == b"1234"

    parent.sub(data)
    assert not child.has(data)
    assert child.get(data) is None


def test_numpy_batches(world, entities):
    position = world.entity("Position", id="low", layout=("2f", 4))
    velocity = world.entity("Velocity", id="low", layout=("2f", 4))

    for i in range(10000):
        e = world.entity()
        e.set(position, pack("ff", 0.0, 0.0))
        e.set(velocity, pack("ff", random(), random()))

    q = world.query("Position, Velocity")
    def process(ps, vs):
        p = np.asarray(ps, copy=False)
        v = np.asarray(vs, copy=False)

        p += v

    for i in range(10):
        iter(q).batch(process)

    for x in world.each(position):
        p = px, py = unpack("ff", x.get(position))
        v = vx, vy = unpack("ff", x.get(velocity))
        assert px == pytest.approx(vx * (i + 1))
        assert py == pytest.approx(vy * (i + 1))


def test_numpy_shared_buffer(world, entities):
    position = world.entity("Position", id="low", layout=("2f", 4))
    velocity = world.entity("Velocity", id="low", layout=("2f", 4))

    for i in range(10000):
        e = world.entity()
        e.set(position, pack("ff", 0.0, 0.0))

    engine = world.entity("engine", components=[velocity])
    engine.set(velocity, pack("ff", 2.0, 3.0))

    q = world.query("Position, [in] Velocity(engine)")
    def process(ps, vs):
        p = np.asarray(ps, copy=False)
        v = np.asarray(vs, copy=False)

        p += v

    for i in range(10):
        iter(q).batch(process)

    for x in world.each(position):
        p = px, py = unpack("ff", x.get(position))
        v = vx, vy = unpack("ff", engine.get(velocity))
        assert px == pytest.approx(vx * (i + 1))
        assert py == pytest.approx(vy * (i + 1))


@pytest.mark.parametrize("format, alignment", (
    ("f", 4),
    ("d", 8),
))
def test_sparse_batches(world, entities, format, alignment):
    sparse = world["flecs","core","Sparse"]

    accumulator = world.entity("accumulator", layout=(format, alignment))
    values =  world.entity("values", layout=(format, alignment), components=(sparse,))

    total = world.entity("total")
    total.set(accumulator, pack(format, 0))

    tags = entities("a","b","c")
    tagsets = tuple(chain.from_iterable(combinations(tags, i) for i in range(len(tags)+1)))

    xs = [
        world.entity(components=choice(tagsets))
        for i in range(10)
    ]

    for x in xs:
        x.set(values, pack(format, random()))

    def process(acc, vals):
        assert acc.strides == (0,)
        assert not acc.readonly

        assert vals.suboffsets == (0,)
        assert vals.readonly

        acc[0] += sum(vals)

    iter(world.query("[inout] accumulator(total), [in] values")).batch(process)

    assert unpack(format, total.get(accumulator))[0] == pytest.approx(sum([
        unpack(format, x.get(values))[0]
        for x in xs
    ]))


def test_readonly_buffer(world):
    data = world.entity("Data", layout=("f",4))
    entity = world.entity("foo", components=(data,))
    entity.set(data, pack("f", 0.0))

    def process(view):
        assert view.readonly
        with pytest.raises(TypeError):
            view[1] = 1

    iter(world.query("[in] Data")).batch(process)
    assert unpack("f", entity.get(data))[0] == pytest.approx(0.0)


def test_broken_buffer(world):
    data = world.entity("Data", layout=("f",4))
    entity = world.entity("foo")

    with pytest.raises(ValueError):
        entity.set(data, b"lol_no")

    assert not entity.has(data)


def test_no_format_buffer(world):
    data = world.entity("Data", layout=(4, 4))
    world.entity("foo").set(data, b"abcd")

    with pytest.raises(BufferError):
        iter(world.query("Data")).batch(lambda view: None)

    assert world["foo"].alive


def test_world_pinning_buffer(world):
    data = world.entity("Data", layout=("f", 4))
    world.entity("foo").set(data, pack("f", 3.1415))

    views = []
    iter(world.query("Data")).batch(views.append)

    full = views.pop()
    hold = full[:]

    assert full[0] == pytest.approx(3.1415)
    with pytest.raises(BufferError):
        world.entity()

    full.release()

    assert hold[0] == pytest.approx(3.1415)
    with pytest.raises(BufferError):
        world.entity()

    hold.release()

    assert world.entity().alive


def test_no_matching_buffers(world):
    world.entity("Data", layout=("f", 4))

    views = []
    iter(world.query("Data")).batch(views.append)
    assert not views

#
