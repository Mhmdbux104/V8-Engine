#!/usr/bin/env python
# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""This program generates a C++ file which can be compiled and run to emit a
preprocessed version of the source .tq file. The first argument is the source
(probably .tq); the second is the destination (probably .cc in the gen
directory). That pair of arguments can be repeated many times for many sources.
The last argument is another output .cc file which will contain main(). The
generated C++ program will expect one command-line argument for each destination
.tq file which should receive the preprocessed text, in the same order as was
originally specified to this script. Note that this form of preprocessing only
supports declarations starting with #, such as #ifdef, not arbitrary macro
expansion within undecorated blocks of Torque source code."""

import sys

def replace_file_contents_if_different(filename, content):
  try:
    with open(filename, 'r') as f:
      existing_content = f.read()
      if (existing_content == content):
        return
  except IOError:
    pass  # Couldn't open or read file, just go ahead and try to write it.

  with open(filename, 'w') as f:
    f.write(content)

def get_source_fn_namespace(file_number):
  return 'tq_gen_ns_{file_number}'.format(file_number=file_number)

def get_source_fn_name(line_number):
  return 'WriteTorqueSourceContentAtLine{line_number}'.format(
      file_number=file_number,line_number=line_number)

def wrap_string(content):
  """Wrap the given content in a C++ string literal."""
  # Find a suitable string delimiter that doesn't exist in the source text.
  # They don't have to be numeric, but this is an easy way to iterate through
  # options until we find something safe.
  delim = ''
  delim_counter = 0
  while ((')' + delim) in content):
    delim_counter += 1
    delim = str(delim_counter)
  return 'R"{delim}({content}){delim}"'.format(delim=delim, content=content)

def wrap_content(file_number, line_number, content, input_type):
  """Generate a C++ function that outputs the content to a stream."""
  result = """namespace {ns} {{
void {fn}(std::ostream& contents_stream, {input_type}) {{
  contents_stream""".format(
      ns=get_source_fn_namespace(file_number),
      fn=get_source_fn_name(line_number), input_type=input_type)
  # Some compilers don't like very long string literals, so break it up.
  MAX_STRING = 509
  for char_index in range(0, len(content), MAX_STRING):
    chunk = content[char_index : char_index + MAX_STRING]
    result += ' << ' + wrap_string(chunk)
  result += ';\n}\n}\n'
  return result

num_torque_files = (len(sys.argv) - 2) / 2
main_fn_content = """int main(int argc, char** argv) {{
  if (argc < {req}) return -1;
""".format(req=num_torque_files + 1)
main_declarations = ''

for file_number in range(num_torque_files):
  ns = get_source_fn_namespace(file_number)
  main_fn_content += '  {ns}::WriteTorqueSourceFile(argv[{num}]);\n'.format(
      ns=ns, num=file_number + 1)
  main_declarations += """namespace {ns} {{
void WriteTorqueSourceFile(const char* file_name);
}}
""".format(ns=ns)
  empty_implementations = ''
  output_file_contents = '#include <iostream>\n#include <fstream>\n'
  writer_fn_content = """
namespace {ns} {{
void WriteTorqueSourceFile(const char* file_name) {{
  std::ofstream contents_stream;
  contents_stream.open(file_name);
""".format(ns=ns)

  with open(sys.argv[file_number * 2 + 1], 'r') as f:
    line_number = 0
    in_preprocessor_block = False
    tq_block_start = 0
    tq_block_content = ''

    def emit_tq_block():
      """Emit C++ code for the block of .tq source that has been accumulated."""
      global empty_implementations
      global output_file_contents
      global writer_fn_content

      if (tq_block_content == ''):
        return  # Nothing to do
      blank_lines = '\n' * (line_number - tq_block_start)

      # We emit two copies of the function for generating each block of Torque
      # source: one with the original content, in the original source order
      # (which might be removed during compilation by the preprocessor), and one
      # at the end which should always be available, which emits enough blank
      # lines that our generated line numbers still match up for error
      # reporting. We use overload resolution to prefer the real source if
      # available but fall back to the empty implementation.
      empty_implementations += wrap_content(file_number, tq_block_start,
                                            blank_lines, 'int')
      output_file_contents += wrap_content(file_number, tq_block_start,
                                           tq_block_content, 'char')
      writer_fn_content += "  {fn}(contents_stream, 'a');\n".format(
          fn=get_source_fn_name(tq_block_start))

    for line in f:
      line_number += 1
      if (in_preprocessor_block or line.strip().startswith('#')):
        emit_tq_block()
        tq_block_content = ''
        # Things for the preprocessor get copied unmodified to the C++ source.
        output_file_contents += line
        # Leave space in the output to keep line numbers correct.
        writer_fn_content += '  contents_stream << "\\n";\n'
        # Support continuation with \ at end of line.
        in_preprocessor_block = line.strip().endswith('\\')
      else:
        if (tq_block_content == ''):
          tq_block_start = line_number
        tq_block_content += line
    line_number += 1
    emit_tq_block()

  output_file_contents += empty_implementations
  output_file_contents += writer_fn_content + """  contents_stream.close();
}
}"""
  replace_file_contents_if_different(sys.argv[file_number * 2 + 2],
                                     output_file_contents)

main_fn_content += '  return 0;\n}\n'
replace_file_contents_if_different(sys.argv[-1],
                                   main_declarations + main_fn_content)
