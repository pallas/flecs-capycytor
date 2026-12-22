# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

import pytest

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

#
