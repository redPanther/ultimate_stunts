#!/usr/bin/env python3
"""Checks that all text files of the project are UTF-8. Needs git."""
import os
import subprocess
import sys

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
files = subprocess.run(["git", "ls-files", "-z"], check=True, capture_output=True).stdout
bad = False
for name in filter(None, files.split(b"\0")):
    if not os.path.isfile(name): continue
    with open(name, "rb") as f: data = f.read()
    if b"\0" in data: continue  # not a text
    try:
        data.decode("utf-8")
    except UnicodeDecodeError as error:
        bad = True
        print(f"{os.fsdecode(name)}, line {data.count(bytes([10]), 0, error.start) + 1}: not UTF-8")
sys.exit(1 if bad else 0)
