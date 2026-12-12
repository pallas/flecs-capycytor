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
                    entity = world.entity()
                    if i:
                        entity.parent = world[parts[:i]]
                    entity.name = name

        return [ world[path] for path in paths ]

    return make

#
