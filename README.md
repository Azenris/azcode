# azcode

> [!NOTE]
> This project was started by hand and is now partially written with AI. All
> code is checked manually.

`azcode` is a small, dynamically typed scripting language and tree-walking
interpreter written in C++23.

The project is a single executable that reads a `.azc` source file, lexes and
parses it into an AST, and executes it. It supports integer and floating-point
numbers, strings, arrays, structs/objects, functions, nested scopes, loops,
assertions, file I/O, and
basic networking through built-in modules. A collection of runnable examples
lives in [`example/`](example/).

## Project layout

- `src/` - lexer, parser, AST/interpreter, value types, OS and network bindings.
- `example/` - example scripts and the test suite used by CTest.
- `vscode-azcode/` - optional VS Code syntax highlighting support.
- `CMakeLists.txt` / `CMakePresets.json` - build and test configuration.

## Building

### Requirements

- CMake 3.21 or newer
- A C++23-capable compiler (the Linux presets use `g++-14`; MSVC is supported on
  Windows)
- Ninja (used by the provided CMake presets)

### Windows

```bat
build.bat debug
```

or for a release build:

```bat
build.bat release
```

Output is written to `build\Windows\<config>\bin\azcode.exe`.

### Linux

```sh
./build.sh debug
```

`build.sh` selects the `linux-debug` / `linux-release` preset on Linux. Output
is written to `build/Linux/gcc14/<config>/bin/azcode`.

You can also invoke CMake directly:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
```

### Running

```sh
azcode example/functions.azc
```

With the Windows build:

```bat
build\Windows\debug\bin\azcode.exe example\functions.azc
```

### Tests

After building, run:

```sh
ctest --preset debug --output-on-failure
```

On Windows, `tests.bat` builds the debug configuration and runs CTest for you.
To clean build output, use `clean.sh` or `clean.bat`.

## Language rules

### Lexical structure

- Statements are separated by newlines; blocks use `{ ... }`.
- Comments are `// line comments` and `/* block comments */` (block comments
  may be nested).
- Strings use double quotes: `"hello"`. Strings may span multiple lines, and
  `\"` escapes a double quote.
- Numbers are integers by default. Decimal literals with a fractional part or
  exponent (for example `1.5`, `.5`, or `1e3`) are floating point. Hexadecimal
  literals use the `0x` prefix (for example `0x7F`) and binary literals use the
  `0b` prefix (for example `0b11111111`). `true` and `false` are keywords
  equivalent to `1` and `0`.
- Identifiers start with a letter or `_` and may contain letters, digits, and
  `_`.
- Statements can be included from another file with `#include "file.azc"`.
  The path is resolved relative to the main script and each file is included
  only once.

### Variables and scoping

- Assignment with `=` creates or updates a variable:
  ```azc
  count = 5
  count += 1
  ```
- Variables first created at top level (global scope) are global.
- Variables first created inside a function, block, loop, or `if` body are
  **local** to that scope. Function arguments and loop variables are local too.
- Name lookup checks the current scope and enclosing scopes. Assigning to an
  existing variable updates that existing variable rather than creating a new
  one. Function scopes can see their own locals and globals, but not locals that
  belong to a sibling or unrelated block.
- A leading dot on a variable forces it to be a **global** variable, including
  when used inside a function or nested block:
  ```azc
  makeGlobal := () {
      .createdHere = 42
  }

  makeGlobal()
  assert createdHere == 42
  ```
- A dot *after* an expression is member access instead:
  ```azc
  person.name = "Ada"
  ```
- Inside a function declared in a struct, `self` refers to that struct and
  `self.parent` refers to the enclosing struct.

### Expressions and values

- Supported values include integers, floating-point numbers, strings,
  booleans (`0`/`1`), binary data, arrays, structs, functions, and file handles.
  Variables are dynamically typed.
- Arithmetic and bitwise operators:
  `+`, `-`, `*`, `/`, `%`, `&`, `|`, `^`.
  Unary `-` and `+` are also supported (for example `-5` or `-value`).
- Comparison operators:
  `==`, `!=`, `<`, `<=`, `>`, `>=`.
- Compound assignments:
  `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`.
- Enums are parse-time numeric constants declared with `enum`:
  ```azc
  enum MY_ENUM = 5
  assert MY_ENUM + 1 == 6

  enum Status
  {
      ok,
      bad = 5,
      unknown,
  }
  assert Status.ok == 0
  assert Status.bad == 5
  assert Status.unknown == 6
  ```
  Enum values must be constant numeric expressions and can reference
  previously declared enums. Grouped enum members start at `0` and
  auto-increment from the previous member unless explicitly assigned.
- Arrays use `[ ... ]` and indexing:
  ```azc
  values = [ 1, 2, 3 ]
  assert values[ 1 ] == 2
  ```
  Trailing commas are allowed. Arrays support methods such as `push`, `pop`,
  `count`, `sort`, and `tally` (`tally` sums numeric elements, treating
  non-numbers as `0`; see `example/arrays.azc`).
- Binary values hold raw byte data, such as decoded base64 or compressed zlib
  output. They support `count()`, indexing (returning a byte value), and
  comparison with other binary values or with strings containing identical
  bytes. Binary values can be passed to `hash`, `base64`, and `zlib` functions
  and written to files with `os.write` (see `example/binary.azc`).
- Structs/objects use `{ ... }` with comma-separated fields. Fields use `=` for
  values and `:=` for functions:
  ```azc
  counter = {
      value = 0,
      inc := () {
          self.value = self.value + 1
          return self.value
      },
  }
  ```
  Struct fields are accessed with `.`, including chained and nested access.
  Structs expose `count()`.
- `self` and `self.parent` are available in struct-declared functions.

### Functions

Functions are declared with `:=`:

```azc
add := ( a, b ) {
    return a + b
}

result = add( 2, 3 )
```

- A function with no explicit `return` returns `0`.
- Calls must match the declared argument count.
- Some built-in functions require their return value to be used or assigned;
  discarding such a return value is a runtime error.

### Control flow

- Conditionals require parentheses around the condition:
  ```azc
  if ( x > 0 ) {
      // ...
  } else if ( x == 0 ) {
      // ...
  } else {
      // ...
  }
  ```
- `while ( condition ) { ... }`
- Ranges and collections can be looped over:
  ```azc
  // Inclusive numeric range (works in either direction)
  for ( i : 1 .. 5 ) { ... }

  // Array elements
  for ( value : values ) { ... }

  // Subrange of an array
  for ( value : values, 2 .. 4 ) { ... }

  // Slice starting at an index for a count of elements
  for ( value : values, 2 : 4 ) { ... }

  // Struct entries, exposed as entry.key and entry.value
  for ( entry : myStruct ) { ... }
  ```
- The current loop index is available as `lidx`.
- Loop bodies support `break` and `continue`.
- `return` exits the current function; `exit code` terminates the program with
  the given exit code.
- `sleep duration` pauses execution. A bare number is in seconds, and units
  `ms`, `s`, `m`, `h`, and `d` are supported. Components can be combined:
  ```azc
  sleep 0.2
  sleep 600 ms
  sleep 2m 30s
  ```

### Output and assertions

- `print` writes without a trailing newline; `println` writes with one.
  `print.out` / `println.out` write to standard output (the default), while
  `print.err` / `println.err` write to standard error:
  ```azc
  println.out "value = %0", 22
  println.err "value = %0", 22
  ```
- Format strings can use `{}` placeholders filled in order, or the
  indexed `%0`, `%1`, ... form (useful for repeating or reordering arguments).
  Use `%%` for a literal `%` and `{{` / `}}` for literal braces:
  ```azc
  println "this = {}, that = {}", 22, 55
  println "name = %0, age = %1", name, age
  ```
  Both `println "fmt", args` and `println( "fmt", args )` forms are accepted.
- `assert condition` fails the program if the condition is false. An optional
  format string can be supplied:
  ```azc
  assert result == 16
  assert result == 16, "expected 16, got %0", result
  ```

### Modules

Built-in modules are loaded with `import`. An optional `> name` suffix binds
the module under a custom name:

```azc
import os
import net
import math
import args
```

- `os` provides file and directory operations such as `open`, `close`,
  `exists`, `mkdir`, `rm`, `read`, `read_line`, `read_file`, `write`,
  `write_line`, and `file_size`, plus `get_time( format )` and
  `get_date( format )`. File handles opened with `os.open()` can be passed to
  the `hash`, `base64`, and `zlib` data functions, and `os.write` accepts both
  strings and binary values. `get_timer()` returns a monotonic millisecond counter
  for measuring elapsed time (for example `elapsed = os.get_timer() - start`).
  Time formats support `HH`, `MM`, and `SS`
  (for example `"HH:MM:SS"`); date formats support `YYYY`, `YY`, `MM`, and
  `DD` (for example `"YY-MM-DD"`). Other characters are copied as-is.
  `list( path, recursive, type )` returns an array of `DirectoryEntry` values for the
  files and folders in `path`. Each entry's string value is its name relative
  to `path`, and `entry_type( entry )` returns one of `"file"`, `"directory"`,
  `"symlink"`, `"block"`, `"character"`, `"fifo"`, `"socket"`, or `"unknown"`.
  Recursion defaults to `false`. The optional `type` filters entries using the
  `DIRECTORY_ENTRY_REGULAR_FILE`, `DIRECTORY_ENTRY_DIRECTORY`,
  `DIRECTORY_ENTRY_SYMLINK`, `DIRECTORY_ENTRY_BLOCK`, `DIRECTORY_ENTRY_CHARACTER`,
  `DIRECTORY_ENTRY_FIFO`, `DIRECTORY_ENTRY_SOCKET`, or `DIRECTORY_ENTRY_UNKNOWN`
  constants. `structure( path )` returns a nested array of the directory tree
  instead: files remain `DirectoryEntry` values, while folders become arrays
  containing their contents. Each folder array exposes its name through
  `.name` (as do `DirectoryEntry` values), and nested folders are arrays
  within it.
  `copy( from, to, recursive )` copies a file or folder; `recursive` defaults
  to `false` and, for folders, only copies the files directly inside the
  folder. `move( from, to, recursive )` has the same signature and deletes the
  source after the copy is verified. `archive( from, to, newest, prune )`
  always copies folders recursively (and also accepts a single file). For
  `archive`, `newest` defaults to `false`, which always takes files from the
  source; when `true`, a source file is only copied if it is newer than the
  destination (or the destination is missing). `prune` defaults to `false`;
  when `true`, destination files and folders that do not exist in the source
  are deleted. All copied, moved, and archived files are verified with
  SHA-256 after transfer, and these functions return `true` on success or
  `false` on failure.
- `net` provides socket operations such as `init`, `quit`, `sockopen`,
  `sockvalid`, `sockclose`, `socktimeout`, `sockname`, `bind`, `listen`,
  `connect`, `send`, and `recv`.
- `math` provides mathematical functions: `abs`, `ceil`, `floor`, `round`,
  `trunc`, `frac`, `sign`, `sqrt`, `cbrt`, `exp`, `exp2`, `log`, `log10`,
  `log2`, `pow`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sinh`,
  `cosh`, `tanh`, `hypot`, `min`, `max`, `clamp`, `next_power_of_2`, and
  `is_power_of_2`. Built-in constants also include `M_E`, `M_PI`, `M_TAU`, and
  `M_SQRT2`. Rounding helpers and `sign` return integers, `next_power_of_2`
  returns an integer, `is_power_of_2` returns a boolean, `min`, `max`, and
  `clamp` preserve the selected operand's numeric type, and real-valued math
  functions return floating-point numbers.
- `hash` provides hashing helpers: `crc32( data )` (or `crc32( data, size )`)
  accepts a string, an array of byte values, a binary value, or an open file
  handle; `fnv_1a( a, b, c )` hashes three
  integer values to a 64-bit result; and `murmur( a, b )` hashes two integer
  values to a 32-bit result. `sha1( data )`, `sha224( data )`, `sha256( data )`,
  `sha384( data )`, `sha512( data )`, and `ripemd160( data )` (each with an
  optional `size` argument) accept the same string, array, binary, or file
  handle inputs and return the digest as a lowercase hexadecimal string.
  SHA-1 and SHA-256 use the CPU SHA extensions when available and fall back to
  software otherwise.
- `base64` provides base64 encoding and decoding: `encode( data )` (or
  `encode( data, size )`) encodes a string, array of byte values, binary value,
  or open file handle to a base64 string; `decode( data )` (or
  `decode( data, size )`) decodes a base64 string, array, binary value, or file
  handle back to a binary value containing the original bytes; and
  `encode_bound( size )` returns the maximum encoded size for `size` input bytes.
- `zlib` provides zlib compression and decompression: `compress( data )` (or
  `compress( data, size )`) compresses a string, array of byte values, binary
  value, or open file handle into a zlib stream stored in a binary value;
  `uncompress( data )` (or `uncompress( data, size )`) decompresses a zlib
  stream back to the original bytes as a binary value; and `compress_bound( size )`
  returns the maximum compressed size for `size` input bytes. The `ZLIB_OK`,
  `ZLIB_STREAM_END`, `ZLIB_NEED_DICT`,
  `ZLIB_STREAM_ERROR`, `ZLIB_DATA_ERROR`, `ZLIB_MEM_ERROR`, `ZLIB_BUF_ERROR`,
  `ZLIB_VERSION_ERROR`, `ZLIB_INPUT_ERROR`, and `ZLIB_UNKNOWN` constants mirror
  zlib result codes.
- `random` provides seeded random number generation: `set_seed( seed )` accepts
  either a single seed or a 9-element state array returned by `get_state()`;
  `i32( max )`, `i32_range( min, max )`, `i64( max )`, and
  `i64_range( min, max )` return inclusive integer values; `f32()`, `f32( max )`,
  `f32_range( min, max )`, `f64()`, `f64( max )`, and `f64_range( min, max )`
  return floating-point values (the no-argument form returns a value in
  `[0, 1)`); and `iproc( chance )` / `proc( chance )` roll a percentage chance
  from `0` to `100`.
- `ease` provides ease curves through `ease.ease( id, ... )` and named functions
  such as `ease.in_quad`, `ease.out_cubic`, or `ease.in_out_bounce`. Each accepts
  either a single normalized value, a percentage plus start/end values, or
  current/end frames plus start/end values. The `EASE_*` constants
  (`EASE_LINEAR` through `EASE_IN_OUT_BOUNCE`) select the curve for `ease.ease`.
- `azcode` exposes interpreter information: `version()` returns the version
  string; `print_version()` prints it; `license()` returns the first-party MIT
  license followed by third-party licenses such as zlib and the random number
  generator; `print_license()` prints it; `started()` returns the script start
  date and time; `print_started()` prints it; `runtime()` returns the elapsed
  run time as `days/hours/minutes/seconds`; and `print_runtime()` prints it.
- `args` is an array of the program arguments.
- `reflect` exposes runtime variable information:
  - `global_count()`, `local_count()` - number of variables in global/current scope.
  - `global_names()`, `local_names()` - arrays of variable names.
  - `global_variables()`, `local_variables()` - arrays of structs with `name`,
    `scope`, `type`, and `value` fields (e.g. `type` is `"ValueType::NumberI64"`).
  - `variable_type( name )` - type string for a visible variable, or `""` if missing.
  - `delete_global( name )` - deletes a global variable, returning 1 if deleted
    and 0 otherwise. Assigning to a deleted global recreates it.

See the files in [`example/`](example/) for complete working examples of the
syntax and built-in modules.
