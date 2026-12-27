# Lists and indexes

This project contains a shared list/index library and four command-line applications. The index stores each distinct number in a balanced binary search tree. A search prints an exact match, or the closest smaller and larger values when there is no exact match.

List and index files are binary: an unsigned 64-bit item count followed by that many signed 32-bit integers. The files are intended for use on the same little-endian computer.

## Build

```bash
cmake -B build -S .
cmake --build build
```

CMake places the shared static library under `build/lib` and the applications under `build`.

## Examples

Create a list file from integers:

```bash
./build/list_builder list.bin 121 43412 4433 5323 440 4844 6767 67 4432 4433
```

Build an index, then search for a number:

```bash
./build/index_builder list.bin index.bin
./build/index_search list.bin index.bin 4432
```

Remove duplicates into a new list file:

```bash
./build/deduplicate_list list.bin unique.bin
```
