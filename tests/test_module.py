# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
import flecs_capycytor as fc

def test_import():
    assert isinstance(fc.__version__, str)

def test_version():
    from importlib.metadata import version
    assert fc.__version__ == version("flecs-capycytor")

def test_world():
    with fc.World() as world:
        print(world)
        print(world.test())
#
