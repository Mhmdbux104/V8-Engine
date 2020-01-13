# Lint as: python3
"""TODO(liviurau): DO NOT SUBMIT without one-line documentation for compare_torque_ouput.

TODO(liviurau): DO NOT SUBMIT without a detailed description of compare_torque_ouput.
"""

from filecmp import dircmp

f = open("gen/torque_comparison_result/result.txt", "w")

f.write('Diffs:\n')


def print_diff_files(dcmp):
  for name in dcmp.diff_files:
    f.write("diff_file %s found in %s and %s \n" % (name, dcmp.left, dcmp.right))
  for sub_dcmp in dcmp.subdirs.values():
    print_diff_files(sub_dcmp)

dcmp = dircmp('gen/torque-generated_x64', 'gen/torque-generated_x86') 
f.close()