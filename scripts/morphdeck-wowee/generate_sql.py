#!/usr/bin/env python3
"""Retired: this generator used to emit server SQL for a second, divergent Purrli (D1/D5/D8).

The only source of AzerothCore server content is modules/mod-morphdeck/data/sql, applied by the
core DB updater. content/creatures/purrli.yaml is a catalog for the WoWee asset lane only.
"""
from __future__ import annotations
import sys

MESSAGE = ('Server SQL is owned by modules/mod-morphdeck/data/sql '
           '(see docs/prod-readiness/SPEC-00-conventions-and-ids.md)')


def main() -> int:
    print(MESSAGE, file=sys.stderr)
    return 1


if __name__ == '__main__':
    sys.exit(main())
