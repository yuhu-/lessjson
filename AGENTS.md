# lessjson Library Development Guide

This repository contains the lessjson zero-allocation JSON library.
Use [README.md](README.md) for the library overview and build features,
and [CONTRIBUTING.md](CONTRIBUTING.md) for coding standards, architecture,
and development practices.

## Build and Test

Build the library and run its Catch2 test suite from the repository root:

```bash
cmake -S . -B build -DLESSJSON_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Tests only build with `LESSJSON_BUILD_TESTS=ON`; CI runs the same sequence.
Requires CMake ≥3.16.

## Implementation Constraints

- Use C++17.
- Avoid heap allocation in the JSON-processing hot path; prefer fixed
  capacity storage and existing small-buffer types.
- No `try/catch` blocks; use assertions instead for compatibility with
  exception-disabled builds (e.g., ESP-IDF).
- Preserve the public API and protocol behavior unless the task explicitly
  requires changing them.
- Keep library changes within this repository and run the relevant tests after
  modifying code.


---
*This project is licensed under the GPL-3.0-or-later.*
