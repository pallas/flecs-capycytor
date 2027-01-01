flecs-capycytor: Python wrapper for Flecs ECS
=====

Introducing `flecs-capycytor`,
a Python wrapper for
[Flecs](https://www.flecs.dev/),
a fast and lightweight
[Entity Component System](https://github.com/SanderMertens/ecs-faq).

Implemented in C using the [Python/C API](https://docs.python.org/3/c-api/),
flecs-capycytor aims to provide a natural Python interface to Flecs while
preserving its semantics and performance.  The goal is to make it
interoperate seamlessly with [NumPy](https://numpy.org/).

## Install
Available on [PyPI](https://pypi.org/project/flecs-capycytor/).

```sh
pip install flecs-capycytor
```

## Usage
```python
import flecs_capycytor as fc

with fc.World() as world:
	dlp = world.entity(name="Derrick", alias="Daddy")
	sfep = world.entity(name="Samuel", parent=dlp, alias="Sammy")
	jasp = world.entity(name="Joseph", parent=dlp, alias="Jojo")

	assert world["Derrick"] == dlp
	assert world["Sammy"] == dlp["Samuel"]
	assert world["Jojo"] == world["Derrick", "Joseph"]

	those_kiddos = world.query("(ChildOf, Derrick)")
	assert set(those_kiddos) == { sfep, jasp }
```

## Development

This project...
* uses
  [uv](https://docs.astral.sh/uv/)
* vendors
  [Flecs](https://github.com/SanderMertens/flecs)
  [v4.2.0](https://github.com/SanderMertens/flecs/releases/tag/v4.2.0)
  [[MIT](https://opensource.org/licenses/MIT)]
* vendors
  [pythoncapi_compat](https://github.com/python/pythoncapi-compat)
  [[0BSD](https://opensource.org/license/0BSD)]


## Status

*v0.2.x* supports...
- World creation & management
- Entity creation, lookup, & lifecycle
- Entity identifiers, names, aliases, & symbols
- Entity hierarchies & scopes
- Queries & independent iterators
- Tags & relationship pairs
- Components & component storage
- NumPy interoperability via the Python buffer protocol

Coming soon...
- Systems & observers
- Bulk entity creation
- Add-ons

## Extra

This project is a toy, created to explore the intersection of Python,
entity-component systems, and batch processing of component data via the
buffer protocol.

License:
* `src/` [MIT](https://opensource.org/licenses/MIT)
* `tests/` [0BSD](https://opensource.org/license/0BSD)
* `scripts/` [0BSD](https://opensource.org/license/0BSD)
* `examples/` [MIT](https://opensource.org/licenses/MIT) AND [0BSD](https://opensource.org/license/0BSD)
* `vendor/flecs/` [MIT](https://opensource.org/licenses/MIT)
* `vendor/pythoncapi_compat/` [0BSD](https://opensource.org/license/0BSD)
