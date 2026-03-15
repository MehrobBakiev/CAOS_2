#!/bin/python3

import sys

with open('output', 'w') as _:
    pass

output = input()
with open('/proc/caos_read_str') as f:
    etalon = f.read()


if output != etalon:
    print(repr(output), '!=', repr(etalon), file=sys.stderr)
    exit(6)
