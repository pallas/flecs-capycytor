# SPDX-License-Identifier: MIT AND 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>
#
# Adapted from https://github.com/SanderMertens/flecs/tree/master/examples/c/queries/cyclic_variables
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
    likes, = world.tags("Likes")
    folks = bob, alice, john, jane = (
        world.entity(name)
        for name in ("Bob", "Alice", "John", "Jane")
    )

    bob.add(likes.pair(alice))
    alice.add(likes.pair(bob))
    john.add(likes.pair(jane))
    jane.add(likes.pair(john))
    bob.add(likes.pair(jane))

    iter = iter(world.query("Likes($X, $Y), Likes($Y, $X)"))
    for entity in iter:
        print(iter["X"], "likes", iter["Y"])

#
