#!/bin/python3

import sys

output = input()
etalon = input()

with open('output', 'w') as f:
    pass

if output != etalon:
    print(repr(output), '!=', repr(etalon), file=sys.stderr)
    exit(6)
