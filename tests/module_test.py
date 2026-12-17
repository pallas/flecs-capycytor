# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

def test_version():
    import flecs_capycytor as fc
    from importlib.metadata import version
    assert fc.__version__ == version("flecs-capycytor")

#
