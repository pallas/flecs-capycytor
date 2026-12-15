# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest
import flecs_capycytor as fc

def test_new_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))
        for e in es:
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

def test_root_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))
        for e in es:
            for i in range(4):
                world.entity().parent = e

        x = world.entity()
        for e in es:
            assert e in world
            for c in e:
                assert c in e
                assert c not in list(iter(world))
                assert c not in x

def test_scoped_entity():
    with fc.World() as world:
        (e := world.entity()).name = "e"
        print(world.scope, e.path)
        print(e)

        world.scope = e
        assert(world.scope == e)
        print(world.scope.name)

        assert(world.entity().parent == world.scope)
        (f := world.entity()).name = "e"
        print(world.scope, e.path)

def test_fixed_id_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity_id(i+10000), range(4)))
        for e in es:
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

def test_fixed_id_in_use():
    with fc.World() as world:
        e = world.entity()
        assert(e.alive)
        with pytest.raises(ValueError):
            world.entity_id(e.id)

        e.delete()
        assert(not e.valid)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
        })

        f = world.entity_id(e.id)
        assert(f.valid)
        assert(not e.valid)
        print({
            "id": f.id,
            "version": f.version,
            "valid": f.valid,
            "alive": f.alive,
            "exists": f.exists,
            "enabled": f.enabled,
        })
        assert(e.id == f.id)
        assert(e.version != f.version)

def test_versioned_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))
        for e in es:
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            e.version = e.version + 1
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            e.version = 10000
            assert(e.alive)
            assert(e.version == 10000)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

    for e in es:
        assert(not e.valid)
        with pytest.raises(ReferenceError):
            e.version = e.version + 1

def test_clear_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity().clear(), range(4)))
        for e in es:
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

def test_delete_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))
        for e in es:
            assert(e.alive)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            e.delete()
            assert(not e.valid)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
            })

def test_recycled_entity():
    with fc.World() as world:
        e = world.entity()
        assert(e.alive)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "alive": e.alive,
            "exists": e.exists,
            "enabled": e.enabled,
        })

        e.delete()
        assert(not e.valid)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
        })

        f = world.entity()
        print({
            "id": f.id,
            "version": f.version,
            "valid": f.valid,
            "alive": f.alive,
            "exists": f.exists,
            "enabled": f.enabled,
        })

        assert(e.id == f.id)
        assert(e.version != f.version)

def test_enable_disable_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))
        for e in es:
            assert(e.alive)
            assert(e.enabled)
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            e.enabled = False;
            assert(e.alive)
            assert(not e.enabled);
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            e.enabled = True;
            assert(e.alive)
            assert(e.enabled);
            print({
                "id": e.id,
                "version": e.version,
                "valid": e.valid,
                "alive": e.alive,
                "exists": e.exists,
                "enabled": e.enabled,
            })

            with pytest.raises(TypeError):
                del e.enabled

def test_orphaned_entity():
    with fc.World() as world:
        es = list(map(lambda i: world.entity(), range(4)))

    for e in es:
        assert(not e.valid)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
        })

        with pytest.raises(ReferenceError):
            e.enabled = False

def test_named_entity():
    with fc.World() as world:
        e = world.entity()

        assert(e.alive)
        assert(e.name is None)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
        })

        e.name = "bob"
        assert(e.alive)
        assert(e.name == "bob")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
        })

        e.name = "dick"
        e.name = "dick"
        assert(e.name == "dick")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
        })

        del e.name
        assert(e.name is None)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
        })

        world.entity().name = "harry"
        with pytest.raises(ValueError):
            world.entity().name = "harry"

def test_aliased_entity():
    with fc.World() as world:
        e = world.entity()

        assert(e.alive)
        assert(e.alias is None)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "alias": e.alias,
        })

        e.alias = "tom"
        assert(e.alias == "tom")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "alias": e.alias,
        })

        with pytest.raises(ValueError):
            world.entity().alias = "tom"

        e.alias = "jerry"
        assert(e.alias == "jerry")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "alias": e.alias,
        })

        world.entity().alias = "tom"
        with pytest.raises(ValueError):
            world.entity().alias = "jerry"

        del e.alias
        assert(e.alias is None)
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "alias": e.alias,
        })

        world.entity().alias = "jerry"

def test_entity_family():
    with fc.World() as world:
        e = world.entity()

        e.name = "daddy"
        assert(e.path == "daddy")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
            "parent": e.parent,
        })

        with pytest.raises(TypeError):
            e.parent = world

        with pytest.raises(ValueError):
            e.parent = e

        e.parent = (p := world.entity())
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
            "parent": e.parent,
        })
        print({
            "id": p.id,
            "version": p.version,
            "valid": p.valid,
            "name": p.name,
            "parent": p.parent,
        })

        p.name = "daddy"
        assert(p.path == "daddy")
        assert(e.path == "daddy.daddy")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
            "parent": e.parent,
        })
        print({
            "id": p.id,
            "version": p.version,
            "valid": p.valid,
            "name": p.name,
            "parent": p.parent,
        })

        with pytest.raises(ValueError):
            del e.parent

        p.name = "buddy"
        assert(p.path == "buddy")
        assert(e.path == "buddy.daddy")
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
            "parent": e.parent,
        })
        print({
            "id": p.id,
            "version": p.version,
            "valid": p.valid,
            "name": p.name,
            "parent": p.parent,
        })

        s = world.entity()
        s.name = "sammy"
        s.parent = e
        assert(s.path == "buddy.daddy.sammy")
        assert(world[s.path] == s)
        assert(world[s.id] == s)
        assert(world[s.path.split(".")] == s)

        j = world.entity()
        j.name = "jojo"
        j.parent = e
        assert(j.path == "buddy.daddy.jojo")
        assert(world[j.path] == j)
        assert(world[j.id] == j)
        assert(world[j.path.split(".")] == j)

        assert(world[s.path] != world[j.path])

        with pytest.raises(ValueError):
            j.name = "sammy"

        with pytest.raises(ValueError):
            x = world.entity()
            x.name = "jojo"
            x.parent = e

        del e.parent
        assert(e.path == "daddy")
        assert(s.path == "daddy.sammy")
        assert(j.path == "daddy.jojo")

        assert(world[e.path.split(".")] == e)
        assert(world[s.path.split(".")] == s)
        assert(world[j.path.split(".")] == j)

        with pytest.raises(KeyError):
            world[(*e.path.split("."), "lizzy")]

        with pytest.raises(KeyError):
            world[( "george", "marty", "marty jr" )]

        e.parent = p

        assert(world[e.path.split(".")] == e)
        assert(world[s.path.split(".")] == s)
        assert(world[j.path.split(".")] == j)

        with pytest.raises(KeyError):
            world[(*e.path.split("."), "lizzy")]

        with pytest.raises(ValueError):
            p.parent = e

        with pytest.raises(ValueError):
            p.parent = s

        with pytest.raises(ValueError):
            p.parent = j

        e.delete()
        assert(p.alive)
        assert(not e.valid)
        assert(not s.valid)
        assert(not j.valid)

def test_entity_paths():
    with fc.World() as world:
        lineage = {
            "presence": None,
                "night": "presence",
                    "destiny": "night",
                    "death": "night",
                    "dream": "night",
                        "orpheus": "dream",
                    "destruction": "night",
                        "barnabas": "destruction",
                    "desire": "night",
                        "miranda": "desire",
                            "rose": "miranda",
                            "jed": "miranda",
                    "despair": "night",
                    "delight": "night", # delirium
        }
        names = set(lineage.keys())

        for name in names:
            world.entity().name = name
            world[name].alias = name

        for child, parent in lineage.items():
            if parent is not None:
                world[child].parent = world[parent]

        for name in names:
            print(world[name].path)

        assert(
            world[("presence","night","destruction","barnabas",)]
            == world["presence"]["night"]["destruction"]["barnabas"]
        )

        delight = world["delight"]

        barnabas = world["barnabas"]
        barnabas.parent = delight

        destruction = world["destruction"]
        names.remove(destruction.name)
        destruction.clear()

        names.remove(delight.name)
        delight.name = "delirium"
        delight.alias = delight.name
        assert(delight.name == "delirium")
        names.add(delight.name)

        with pytest.raises(KeyError):
            world[("presence","night","delight","barnabas",)]

        def ancestors(entity):
            if entity:
                while (entity := entity.parent) is not None:
                    yield entity

        for name in names:
            entity = world[name]
            ancestry = list([entity.name, *map(lambda e: e.name, ancestors(entity))])
            assert(entity.path == ".".join(reversed(ancestry)))

            print(entity.path)

        assert(
            world[("presence","night","delirium","barnabas",)]
            == world["presence"]["night"]["delirium"]["barnabas"]
        )

        with pytest.raises(KeyError):
            world[("presence","night","destruction","barnabas",)]

def test_entity_symbols():
    with fc.World() as world:
        e = world.entity()
        e.name = "earle"
        e.symbol = "pops"
        print({
            "id": e.id,
            "version": e.version,
            "valid": e.valid,
            "name": e.name,
            "parent": e.parent,
            "symbol": e.symbol,
        })

        m = world.entity()
        m.name = "michael"
        m.parent = e
        m.symbol = "mickey"
        print({
            "id": m.id,
            "version": m.version,
            "valid": m.valid,
            "name": m.name,
            "parent": m.parent,
            "symbol": m.symbol,
        })
        m.symbol = "michael"

        f = world.entity()
        f.name = "frank"
        f.parent = e
        f.symbol = "françois"
        print({
            "id": f.id,
            "version": f.version,
            "valid": f.valid,
            "name": f.name,
            "parent": f.parent,
            "symbol": f.symbol,
        })

        f.symbol = "frank"
        with pytest.raises(ValueError):
            f.symbol = "pops"

        e.clear()
        f.symbol = "pops"
        print({
            "id": f.id,
            "version": f.version,
            "valid": f.valid,
            "name": f.name,
            "parent": f.parent,
            "symbol": f.symbol,
        })
#
