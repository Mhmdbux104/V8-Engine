# Test262 Python Harness

### Usage

Loaded as a module, this project defines a single function, `parseTestRecord`.
This function creates an object representation of the metadata encoded in the
"frontmatter" of the provided Test262 test source code.

`test262.py` is an executable designed to execute Test262 tests. It is exposed
for public use. For usage instructions, invoke this executable with the
`--help` flag, as in:

    $ test262.py --help

### Tests

Run the following command from the root of this projcet:

    $ python -m unittest discover test

# Forked

This copy is forked from the following commit:

https://github.com/test262-utils/test262-harness-py/commit/278bcfaed0dcaa13936831fb1769d15e7c1e3b2b
