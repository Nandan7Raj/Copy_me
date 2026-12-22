# Copy_Me

A small multithreaded file copier written in C++20. It is a learning project: one thread reads the source file, another writes the target file, and a fixed pool of reusable buffers passes data between them.

## Features

- Two-thread pipeline: a reader (producer) and a writer (consumer).
- Fixed ring of preallocated chunks. Buffers are swapped between threads, so nothing is allocated or copied while the file is being copied.
- Bounded memory use: 18 chunks of 64 KB, about 1.1 MB in total.
- Command-line parsing with `boost::program_options`.
- Refuses to overwrite an existing target file.
- Built with `/W4 /WX` on MSVC (`-Wall -Wextra -Wpedantic -Werror` on other compilers).

## Requirements

- CMake 3.15 or newer
- A C++20 compiler (developed with MSVC from Visual Studio, x64)
- vcpkg (manifest mode). Dependencies come from `vcpkg.json`:
  - `boost-program-options`
- Network access on the first configure, so vcpkg can fetch and build Boost

## Build

From a Visual Studio **x64** developer environment (for example "x64 Native Tools Command Prompt"):

```
cmake --preset x64-debug
cmake --build out/build/x64-debug
```

Or open the folder in Visual Studio, select the `x64 Debug` configuration, and run Build All.

The first configure downloads and builds Boost, which takes a few minutes.

Note: if CMake picks the 32-bit compiler (`Hostx86/x86/cl.exe`), configuration fails with a Boost "64bit" version error. Configure from an x64 developer environment, and add `--fresh` once to clear the cached compiler.

The executable is created at:

```
out/build/x64-debug/Copy_Me/copy_me.exe
```

The Boost DLL is placed next to it, so run the program from that folder.

## Usage

```
copy_me [-s] <source_file> [-t] <target_file>
```

| Option | Description |
|---|---|
| `-h`, `--help` | Show help |
| `-s`, `--source` | Source file (required) |
| `-t`, `--target` | Target file (required) |

Both of these forms work:

```
copy_me source.txt target.txt
copy_me -s source.txt -t target.txt
```

Relative paths are resolved against the current directory. The target file must not already exist.

## How it works

```
 FILE ──read──> READER <──swap──> RING (16 slots) <──swap──> WRITER ──write──> FILE
 (source)       [chunk]                                      [chunk]          (target)
```

- Startup allocates 16 ring slots plus one chunk for the reader and one for the writer, each 64 KB. This is the only allocation.
- The reader fills its chunk from the source file and calls `push`, which swaps it with the slot at `tail`. The reader gets that slot's spare chunk back.
- The writer calls `pop`, which swaps its empty chunk with the slot at `head`. It then writes the full chunk to the target file.
- A swap only exchanges the vectors' internal pointers, so it costs O(1) and copies no data.
- `DataChunk::size` records how many bytes of a chunk are valid, because the last chunk of a file is usually smaller than 64 KB.
- When the ring is full the reader waits, and when it is empty the writer waits (mutex plus condition variables).
- The reader calls `set_finished()` at the end of the file. `pop` returns `false` only when the ring is finished and empty, so no data is lost.
- If the writer cannot open the target file, it calls `set_finished()` so the reader stops instead of hanging.
- Both threads report failures (open, read, write or flush errors) through a shared `std::atomic<bool>`. `execute_copy` returns `false` and the program exits with code 1 in that case.

## Project layout

```
CMakeLists.txt            Top-level CMake project
CMakePresets.json         Configure presets (x64/x86, debug/release)
vcpkg.json                Dependency manifest (Boost program_options)
Copy_Me/
  CMakeLists.txt          Target definition, Boost, warning flags
  main.cpp                Argument parsing and validation
  FileCopier.h/.cpp       execute_copy(): starts the reader and writer threads
  Chunk_queue.h/.cpp      Fixed ring of chunks with swap-based push/pop
  FileDir/Source.txt      Sample input file
```

## Known limitations

- If the copy fails part-way (for example the source cannot be read), the partially written or empty target file is left on disk and is not deleted.
- Chunk size (64 KB) and ring size (16 slots) are constants in `FileCopier.cpp` and are not configurable from the command line.
- The success message always says "using 2 threads".
