# SPDX-License-Identifier: 0BSD
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

# /// script
# dependencies = []
# ///

def main(*names):
    from loguru import logger as log
    from pathlib import Path
    from urllib.parse import urljoin
    from urllib.request import urlretrieve
    import tomllib

    root = Path(__file__).resolve().parents[1]

    with (root / "pyproject.toml").open("rb") as file:
        vendors = tomllib.load(file)["tool"]["vendor"]

    for name in names or vendors:
        spec = vendors[name]
        vers = spec["version"]
        base = spec["url"].format(**spec)
        dest = root / "vendor" / name
        dest.mkdir(parents=True, exist_ok=True)
        log.info(f"vendoring {name} {vers} into {dest}")

        for local, remote in spec["files"].items():
            url = urljoin(base, remote)
            filename = dest / local
            log.info(f"fetching {local} from {url}")
            urlretrieve(url, filename)

        (dest / "VERSION").write_text(vers)

if __name__ == "__main__":
    import sys
    main(*sys.argv[1:])

#
