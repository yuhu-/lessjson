# lessjson

Zero-allocation, streaming JSON pull-parser and writer for C++17.

Designed for embedded and resource-constrained targets (no exceptions, no RTTI,
no heap allocation in the hot path). Extracted from the [eBUS library](https://github.com/yuhu-/ebus).

## Features

- **JsonReader** — pull-parser operating directly on `string_view`, no DOM, no heap
- **JsonWriter** — streaming writer with fixed stack buffer, RAII container scopes
- Chunked/streaming input via `feed()` / `end_of_input()`
- Strict structural validation
- Dot-separated path extraction (`get("bus.window_us")`)
- C++17, no `try/catch`, ESP-IDF compatible

## Build

```bash
cmake -S . -B build -DLESSJSON_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## License

---
*This project is licensed under the [GPL-3.0-or-later](LICENSE).*
