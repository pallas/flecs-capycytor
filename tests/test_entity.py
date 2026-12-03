# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

def test_new_entity():
    import flecs_capycytor as fc
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(10)))
        for e in es:
            assert(e.is_alive())

def test_clear_entity():
    import flecs_capycytor as fc
    with fc.World() as world:
        es = list(map(lambda i: world.entity().clear(), range(10)))
        for e in es:
            assert(e.is_alive())

def test_delete_entity():
    import flecs_capycytor as fc
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(10)))
        for e in es:
            assert(e.is_alive())
            e.delete();
            assert(not e.is_alive())

def test_orphaned_entity():
    import flecs_capycytor as fc
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(10)))

    for e in es:
        assert(not e.is_alive())

#
