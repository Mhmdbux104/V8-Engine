# Lint as: python3
"""TODO(liviurau): DO NOT SUBMIT without one-line documentation for compare_torque_ouput.

TODO(liviurau): DO NOT SUBMIT without a detailed description of compare_torque_ouput.
"""

import re
import subprocess
import sys

assert len(sys.argv) > 3

def process_output(pargs):
  return subprocess.Popen(pargs,
    stdout=subprocess.PIPE, 
    stderr=subprocess.PIPE).communicate()[0]

f = open("%s/result.txt" % sys.argv[3], "w")
folder_diffs = process_output(['diff', '-q', '-r', sys.argv[1], sys.argv[2]])
if folder_diffs:
  f.write(folder_diffs + '\n')
  file_differences = [line for line in folder_diffs.split('\n') if line]
  for diff_line in file_differences:
    diff_command = re.sub(r'Files (.*) and (.*) differ', r'diff \1 \2', diff_line)
    f.write('\n\n%s\n' % diff_command)
    f.write(process_output(diff_command.split()))
f.close()

if folder_diffs:
  print(folder_diffs)
  sys.exit(1)