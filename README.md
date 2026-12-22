# JVM Bytecode Disassembler & Interpreter (C++11)

A **Java Virtual Machine (JVM) bytecode viewer, disassembler, and interpreter** written in **C++11** supporting Java 2, 6, and 8 `.class` files.

Built for the *Basic Software (CIC0104)* course at the **University of Brasília (UnB)**, the project parses and inspects `.class` binary structures (similar to `jclasslib`) and executes compiled Java bytecode directly through a custom JVM runtime.

---

## Key Highlights

- **`.class` Reader & Disassembler (`-e`):** Parses and prints magic number, version, constant pool (with resolved indices and symbolic references), access flags, fields, methods, attributes, and decoded bytecode mnemonics.
- **JVM Bytecode Interpreter (`-i`):** Implements **201 out of 202 valid JVM opcodes (`0x00`–`0xC9`)** — only `invokedynamic` (`0xBA`) is intentionally omitted — with support for execution frames, operand stack, heap objects, method invocation, and Java exception handling.
- **Cross-Platform Build:** CMake build supporting Linux (GCC/Clang with `-std=c++11`) and 32-bit Windows via MSYS2/MinGW (`-DJVM_32BIT=ON`).
- **Testing & Documentation:** Integrated **CTest** unit/integration suite, Java `.class` test runner (`tests/run_java_tests.sh`), and automated **Doxygen** documentation.

---

## Project Structure

```text
.
├── CMakeLists.txt          # CMake build configuration (C++11, CTest, Doxygen)
├── include/                # Public headers (classfile parser & include/jvm/)
├── src/                    # Core disassembler & JVM runtime (src/jvm/)
├── examples/               # Sample Java programs & .class binaries (fatorial, fibonacci, Excecoes, ...)
├── tests/                  # CTest suites & run_java_tests.sh
├── docs/                   # Architecture, design decisions, and delivery notes (PT-BR)
└── doxygen/                # Doxygen configuration
```

---

## Building

### Linux (GCC / Clang, C++11)

```bash
cmake -S . -B build -DBUILD_DOCS=OFF
cmake --build build -j
```

### Windows / MinGW (32-bit)

Using MSYS2/MinGW-i686:

```bash
cmake -S . -B build -G "MinGW Makefiles" -DJVM_32BIT=ON -DBUILD_DOCS=OFF
cmake --build build -j
```

---

## Usage

```bash
# Inspect and disassemble a .class file (jclasslib-style output)
./build/src/jvm -e examples/fatorial.class

# Execute the main method of a Java class
#   -i <Class>   Internal class name (also accepts Class.class / path)
#   -d <dir>     Classpath directory (default: ".")
./build/src/jvm -i fatorial -d examples

# Pass command-line arguments to main(String[])
./build/src/jvm -i fatorial -d examples 10

# List opcodes without an implemented handler
./build/src/jvm --unimplemented

# Show CLI help
./build/src/jvm --help
```

**Exit codes:** `0` success • `1` uncaught Java exception • `2` unimplemented bytecode • `3` unsupported native method • `4` file/read error.

---

## Running Tests

```bash
# CTest suite
cd build && ctest --output-on-failure

# End-to-end Java example tests (requires javac/java)
./tests/run_java_tests.sh
```

---

## Documentation

Generate the HTML documentation with Doxygen:

```bash
cmake -S . -B build-docs -DBUILD_DOCS=ON
cmake --build build-docs --target docs
# Open build-docs/docs/html/index.html
```

Additional technical documentation (in Portuguese):
- [JVM Architecture](docs/ARQUITETURA.md) — execution flow, exception handling, and runtime data structures
- [Design Decisions](docs/DECISOES.md) — implementation trade-offs
- [Delivery Notes](docs/ENTREGA.md) — build environment and known limitations
