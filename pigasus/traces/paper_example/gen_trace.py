N = 1000
L = 40

import numpy as np

# Generate random array of size N with 0 or 1 with probability p
p = 0.01

arr = np.random.choice([0, 1], size=N, p=[1 - p, p])

# Write to 1_half.csv
with open('pigasus/traces/paper_example/1_half.csv', 'w') as f:
    f.write('packet_size,packet_work\n')
    for i in range(N):
        for j in range(L):
            if arr[i] == 1:
                f.write('40,40\n')
            else:
                f.write('40,20\n')
    f.close()
