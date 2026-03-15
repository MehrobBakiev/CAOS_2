#!/bin/python3

import sys

output = input()
etalon = input()

if output != etalon:
    print(repr(output), '!=', repr(etalon), file=sys.stderr)
    exit(6)
