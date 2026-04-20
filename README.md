# MiniLang

MiniLang is a two-part educational systems project written in C. It combines a custom compiler with an operating-system-style execution simulator to demonstrate how source code can be translated into low-level machine instructions and then executed inside a simulated runtime.

The project is split into three main pieces:

- `compiler.c` - a MiniLang compiler front end with a lexer, recursive-descent parser, AST construction, and code generation.
- `phase1.c` - a basic OS simulator with fixed memory, a custom instruction set, and a fetch-decode-execute loop.
- `phase2.c` - an extended OS simulator with paging, page tables, virtual-to-physical address translation, and interrupt handling.

The generated `output.job` file is the bridge between the compiler and the simulator. The compiler emits a job file, and the phase 2 simulator executes it.

## Project Goal

The goal of this project is to build a small operating system and compiler pipeline from scratch, rather than relying on a real compiler or real operating system services. It models the most important ideas behind language processing and systems execution:

- lexical analysis
- parsing
- abstract syntax trees
- code generation
- job loading
- instruction execution
- memory management
- paging and page tables
- interrupts and error handling

## How the Pipeline Works

1. A MiniLang source program is written.
2. `compiler.c` reads the source character by character.
3. The lexer converts characters into tokens.
4. The parser validates the grammar and builds an AST.
5. The code generator converts the AST into the custom instruction set.
6. The compiler writes the result to `output.job`.
7. `phase2.c` loads the job file.
8. The simulator maps pages into frames and translates addresses.
9. The fetch-decode-execute loop runs the generated program.
10. Interrupts handle input, output, faults, and termination.

## Components

### `compiler.c`
This file implements the compiler front end for MiniLang.

What it currently supports:
- identifiers and integer literals
- arithmetic expressions using `+` and `-`
- comparison operators such as `>`, `<`, `==`, and `!=`
- `if` / `else`
- `while`
- `print(...)`

The compiler uses three main stages:
- lexer: scans raw text into tokens
- parser: checks syntax using recursive descent parsing
- AST: stores program structure in tree form
- code generator: emits low-level simulator instructions

The output is written as a job file in the format expected by the simulator.

### `phase1.c`
This is the first OS simulator stage.

It models:
- 100-word memory
- a small register set
- a 4-character instruction register
- a custom ISA with `GD`, `PD`, `LR`, `SR`, `CR`, `BT`, and `H`
- simple job control cards such as `$AMJ`, `$DTA`, and `$END`

This version is the simplest execution environment and is useful for understanding how instructions move through memory and registers.

### `phase2.c`
This is the more advanced OS simulator stage.

It extends phase 1 with:
- 300-word physical memory
- 30 frames of size 10
- page tables
- virtual address translation
- random frame allocation
- interrupt registers `SI`, `TI`, and `PI`
- time and line limit enforcement using `TTL` and `TLL`
- page-fault and operand validation logic

This version is closer to a real OS memory-management model.

## Custom Instruction Set

The simulator understands a small custom ISA:

- `GD` - get data
- `PD` - print data
- `LR` - load register
- `SR` - store register
- `CR` - compare register
- `BT` - branch if true
- `H` - halt

These instructions are enough to model data movement, comparisons, control flow, and I/O.

## Build and Run

### Build the compiler
Using GCC:

```bash
gcc compiler.c -o compiler.exe
```

### Build the simulators

```bash
gcc phase1.c -o phase1.exe
gcc phase2.c -o phase2.exe
```

### Run the compiler
The compiler currently includes a built-in sample program in `main()` and also supports reading a source file if you pass a path as the first argument.

```bash
./compiler.exe
```

or

```bash
./compiler.exe sample.mini
```

It prints lexer and parser output to the console and writes the generated job file to `output.job`.

### Run the OS simulator
The simulator expects job input files in the required format.

- `phase1.c` reads from `input2.txt` and writes to `output3.txt`.
- `phase2.c` reads from `input.txt` and writes to `output.txt`.

Make sure the expected input file is present before running either simulator.

## Example Output Flow

A typical workflow is:

- write MiniLang source code
- compile it into `output.job`
- feed the generated job into the simulator
- observe execution, memory mapping, and final output

## What This Project Demonstrates

This project shows that I understand both compiler construction and operating systems fundamentals.

From the compiler side, it demonstrates:
- tokenization
- parsing
- AST design
- code generation

From the systems side, it demonstrates:
- memory layout
- instruction execution
- paging and page tables
- interrupt handling
- low-level job control

## Notes

- This is an educational simulator, not a production OS or production compiler.
- The compiler and simulators are intentionally small so the control flow and memory behavior are easy to study.
- `output.job` is generated as part of the pipeline and should be treated as a build artifact.

## File Overview

- `compiler.c` - compiler front end and job generator
- `phase1.c` - base OS simulator
- `phase2.c` - paged OS simulator
- `output.job` - generated job file
- `README.md` - project overview and usage guide

## Summary

MiniLang is a from-scratch systems project that connects a compiler pipeline to a custom OS simulator. It is designed to show how high-level language constructs can be lowered into machine-like instructions and executed inside a paged memory environment with interrupts and runtime limits.