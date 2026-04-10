#!/bin/python3

import sys

with open('output', 'w') as _:
    pass

output = input().strip()
with open('/proc/caos_read_str') as f:
    etalon = f.read().strip()


if output != etalon:
    print(repr(output), '!=', repr(etalon), file=sys.stderr)
    exit(6)
