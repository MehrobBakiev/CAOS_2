#! /bin/python3
import base64
import sys
import subprocess
import os

b64encoded_present_selector = """PRESENT_SELECTOR_PLACEHOLDER"""

finput = sys.stdin.read()

res = subprocess.run(["python3", sys.argv[1]], shell=False, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                     encoding='utf-8', input='')

if res.stderr:
    print(res.stderr, file=sys.stderr)

if res.returncode:
    print("Letter generation failed", res.returncode)
    print(res.stdout)
    exit(1)

finput = finput.replace('_letter_holder_', res.stdout.strip())

with open(os.open('present_selector', os.O_CREAT | os.O_WRONLY, 0o777), "wb") as f:
    f.write(base64.b64decode(b64encoded_present_selector))

res = subprocess.run(["./present_selector"], shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, input=finput,
                     encoding='utf-8')

if res.stderr:
    print(res.stderr, file=sys.stderr)

print(res.stdout, end='')

if res.returncode:
    print(res.returncode)
    exit(res.returncode)
