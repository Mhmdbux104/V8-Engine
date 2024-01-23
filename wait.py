import time
import sys

time.sleep(1)

assert len(sys.argv) > 1
output = sys.argv[1]

with open(output, 'w') as f:
  f.write('test')