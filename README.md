# statapp

A C++17 / CMake application that parses `.stat` files and prints a structured work report.

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Run

```bash
./build/statapp -i examples/sample.stat
```

## Format

- `= ...` starts a category
- `== ...` starts a subcategory
- task lines contain an id followed by one or more success-rate values

Multiple rates on a task line are treated as retries. The task work is computed as:

`1 - Π(1 - rate_i)`

The subcategory and category work are the arithmetic mean of their children.
