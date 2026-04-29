#!/usr/bin/env python3
import sys
import json
import re

# simple parser for benchmark output
with open(sys.argv[1]) as f:
    text = f.read()
    # extract speedup numbers, etc. (placeholder)
    print("Parsed results (example):")
    print(text[:200])