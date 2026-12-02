# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

def test_import():
    import flecs_capycytor as fc
    assert isinstance(fc.__version__, str)

def test_version():
    import flecs_capycytor as fc
    from importlib.metadata import version
    assert fc.__version__ == version("flecs-capycytor")

def test_world():
    import flecs_capycytor as fc
    with fc.World() as world:
        print(world)
        print(world.test())
#
