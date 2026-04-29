#!/usr/bin/env python3
import matplotlib.pyplot as plt
import numpy as np
import sys

data = np.loadtxt(sys.stdin, skiprows=1)
threads = data[:,0]
speedup = data[:,2]
plt.plot(threads, speedup, 'o-', label='K‑way merge')
plt.plot(threads, threads, '--', label='Ideal')
plt.xlabel('Threads')
plt.ylabel('Speedup')
plt.legend()
plt.grid(True)
plt.savefig('speedup.png')
print("Plot saved as speedup.png")