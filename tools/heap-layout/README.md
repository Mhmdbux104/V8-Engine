# Heap Layout

Heap layout is a HTML-based tool for visualizing V8-internal page layout.

The tool consumes log files produced by d8 (or Chromium) by passing
`--trace-gc-heap-layout`.


Hosting requires a web server, e.g.:

    cd tools/heap-stats
    python -m SimpleHTTPServer 8000 
    or
    python3 -m http.server
