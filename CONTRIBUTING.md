# Contributing to lessjson

Thank you for your interest in contributing to lessjson! To maintain high code quality and architectural consistency, please follow these guidelines.

## Coding Standards

### C++ Version
*   **C++17**: Strictly adhere to C++17 features. Do not use C++20 or later features unless a polyfill is provided.

### Naming Conventions
*   **Classes and Structs**: `PascalCase` (e.g., `JsonReader`, `JsonWriter`).
*   **Methods and Functions**: `camelCase` (e.g., `hasToJson`, `writeField`). Exception: Container-like interface methods (e.g., `size()`, `empty()`) and std-style traits use `snake_case` for STL compatibility.
*   **Variables and Parameters**: `snake_case` (e.g., `buffer_size`, `max_depth`).
*   **Constants and `constexpr`**: `snake_case` (e.g., `max_recursion_depth`, `writer_buffer_size`). Prefer grouping related constants into namespaces.
*   **Enumerators**: `lowercase` (e.g., `object_start`, `array_end`) — enumerators are constants.
*   **Private Members**: `snake_case_` with a trailing underscore (e.g., `buffer_`, `pos_`). Plain data fields of structs take no underscore.
*   **Macros and Feature Flags**: `SCREAMING_SNAKE_CASE` (e.g., `LESSJSON_BUILD_TESTS`). This style is strictly reserved for preprocessor defines.
*   **Files and Directories**: `snake_case` (e.g., `json_reader.cpp`, `protocol_limits.hpp`).

### Class Structure and Ordering
Members in classes that implement logic or state machines should follow this order:

1.  **Public Types & Constants**: Enums, `using` aliases, and nested public structs.
2.  **Lifecycle & Static Factories**: Constructors, Destructor, and `static` creation methods.
3.  **Special Members & Operators**: Deleted/defaulted copy/move functions and operator overloads.
4.  **Configuration**: Setters and Getters.
5.  **Working Methods**: The core functional logic of the class.
6.  **Status/Telemetry**: Methods for inspecting current state.
7.  **Private Section**: Internal type definitions, private member variables, private helper methods.

### Comments
Comments follow the reader, and the rule is deletion-tested: if removing a comment loses information the code does not contain, it stays; if it restates the signature, it goes. No blanket coverage, no `@param` filler for self-evident arguments.

1.  **Public headers (`include/lessjson/*`) get contract comments.** State what the code cannot show: units, ownership, defaults, failure modes. `/** */` brief-first.
2.  **Internals (`src/lessjson/*`) get why-comments only.** Comment only what the implementation cannot show: accepted-by-design trade-offs, edge cases, and invariants.
3.  **Normalize touched files, never reformat the world.** New code follows this rule; old styles converge file by file as code is touched.
4.  **License headers carry the creation year only.** Every source file (`.cpp`/`.hpp`) opens with `Copyright (C) <year> Roland Jax` — co-authors appended — and `SPDX-License-Identifier: GPL-3.0-or-later`. The year is the file's creation year, written once and never revised: no ranges, no annual bumps.

### Memory Management
*   **Avoid Heap Allocation**: Do not allocate memory on the heap in performance-critical code. Use pre-allocated buffers and reuse existing capacities.
*   **Small Buffer Optimization**: `JsonWriter` utilizes a fixed-size stack buffer (default 128 bytes) to prevent heap spikes during serialization. `JsonReader` operates directly on `string_view` with no heap allocation.
*   **Standard Library**: Be mindful of `std::vector` and `std::string` usage in performance-critical sections to avoid hidden allocations.
*   **No Exceptions**: Do not use `try/catch`. Use assertions instead for compatibility with exception-disabled builds (e.g., ESP-IDF).

## Project Structure

*   `include/lessjson/`: Public API headers.
*   `src/lessjson/`: Implementation sources.
*   `tests/`: Catch2 test executables.

## Testing

Every contribution should be accompanied by appropriate tests.

*   **Catch2**: is our preferred framework for unit testing. New tests should be added to the `tests/` directory.

### Running Tests

```bash
cmake -S . -B build -DLESSJSON_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## How to Submit Changes

1.  **Small Commits**: Keep your commits atomic and focused on a single change.
2.  **Naming**: Ensure all new files follow the `snake_case` naming rule.
3.  **Headers**: Ensure every new file starts with the standard project license header.
4.  **Pull Requests**: Submit your changes via a Pull Request. Ensure that all tests pass before submission.

---
*This project is licensed under the GPL-3.0-or-later.*
