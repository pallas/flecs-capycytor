# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/queries/component_inheritance
#
# Upstream portions
# * copyright Sander Mertens
# * copyright Meta Platforms, Inc. and affiliates
# * licensed under MIT, see vendor/flecs/LICENSE
#
# Original contributions and modifications...
# * copyright Derrick Lyndon Pallas
# * offered under 0BSD, see LICENSE.0BSD

import flecs_capycytor as fc

with fc.World() as world:
    unit, = world.tags("Unit")

    combat_unit = world.entity("CombatUnit", bases=(unit,))

    melee_unit = world.entity("MeleeUnit", bases=(combat_unit,))
    ranged_unit = world.entity("RangedUnit", bases=(combat_unit,))

    warrior = world.entity("Warror", bases=(melee_unit,))
    warriors = {
        i: world.entity(f"warrior {i}", components=(warrior,))
        for i in range(1,3)
    }

    wizard = world.entity("Wizard", bases=(ranged_unit,))
    wizards = {
        i: world.entity(f"wizard {i}", components=(wizard,))
        for i in range(1,3)
    }

    marksman = world.entity("Marksman", bases=(ranged_unit,))
    marksmen = {
        i: world.entity(f"marksman {i}", components=(marksman,))
        for i in range(1,3)
    }

    builder = world.entity("Builder", bases=(unit,))
    builders = {
        i: world.entity(f"builder {i}", components=(builder,))
        for i in range(1,3)
    }

    for i, entity in enumerate(world.query("RangedUnit")):
        print(f"Unit {i} found: { entity.name }")

#
