#!/bin/python3

import subprocess

try:
    res = subprocess.run(['../server',  '23456'])
except KeyboardInterrupt:
    pass
