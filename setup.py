# SPDX-License-Identifier: MIT
# Author: Derrick Lyndon Pallas <derrick@pallas.us>

from json import dumps
from setuptools import setup
from setuptools.command.build_ext import build_ext

class BuildExt(build_ext):
    def build_extensions(self):
        version = self.distribution.get_version()
        for extension in self.extensions:
            extension.define_macros.extend([
                ("MOD_VERSION", dumps(version)),
                ("FLECS_CONFIG_HEADER", True),
            ])
            super().build_extensions()

setup(cmdclass={ "build_ext": BuildExt })

#
