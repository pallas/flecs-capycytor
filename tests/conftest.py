# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
import flecs_capycytor as fc

@pytest.fixture
def world():
    with fc.World() as world:
        yield world

@pytest.fixture
def other():
    with fc.World() as world:
        yield world

@pytest.fixture
def entities(world):
    def make(*paths):
        for path in paths:
            parts = path.split(".")
            for i, name in enumerate(parts):
                if parts[:i + 1] not in world:
                    parent = world[parts[:i]] if i else None
                    entity = world.entity(name=name, parent=parent)

        return [ world[path] for path in paths ]

    return make

@pytest.fixture
def query_all(world):
    return world.query("_")

@pytest.fixture
def childof(world):
    tag = world["flecs.core.ChildOf"]
    return lambda e : tag.pair(e)

#
