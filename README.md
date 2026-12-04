# Compiler Construction Phase 3 - Three-Address Code Generation

This project extends the Phase 1 table-driven lexer and the Phase 2
table-driven LL(1) parser so that every statement in the function body is
translated into numbered three-address code (TAC) using backpatching.

The parser runs on the LL(1) grammar from Assignment 3 (Task 2). The
semantic actions of the Assignment 3 SDT are action symbols inside the
productions. They are pushed onto the parse stack together with the
grammar symbols and run when they are popped. No separate translator or
recursive-descent pass is used.

The grammar, action symbols and semantic stack layout are documented in
[`Phase3Docs/`](Phase3Docs/README.md). The Phase 2 documentation is in
[`Phase2Docs/`](Phase2Docs/README.md).

## Requirements

- A C++11 compiler such as `g++`
- No external libraries. The lexer, parse stack, semantic stack,
  quadruple array, backpatch lists, string pool and temporaries are all
  implemented in `main.cpp` without STL containers or `std::string`.

## Build and run

### Windows

Run `build_and_run.bat` from this folder. It compiles the program, runs
Inputs A, B and C, saves each run's outputs in `outputs\InputA`,
`outputs\InputB` and `outputs\InputC`, and then runs `Sourcecode.txt`.

### Manual command line

```text
g++ -std=c++11 -Wall -Wextra -pedantic main.cpp -o parser
parser InputA.txt
parser InputB.txt
parser InputC.txt
```

The executable reads the source path from its first command-line argument.
With no argument it reads `Sourcecode.txt`, which contains Input A.

### Automated check

```text
sh tests/run_tests.sh
```

The script rebuilds the program and checks the following:

- For Inputs A and B, `ThreeAddressCode.txt` matches the expected TAC from
  the specification line for line.
- For Inputs A and B, `TACResult.txt` matches exactly and no `goto _`
  remains.
- For Input C, `ThreeAddressCode.txt` is empty, `TACResult.txt` reads
  `TAC NOT GENERATED: syntax errors found`, and `SyntaxErrors.txt` shows the
  SCAN/POP recovery.

## Program flow

```text
Sourcecode.txt -> Phase 1 lexer (Token.txt, Error.txt)
               -> LL(1) parser with action symbols (ParseTrace.txt,
                  SyntaxErrors.txt, ParseResult.txt)
               -> TAC output (ThreeAddressCode.txt, BackpatchLog.txt,
                  TACResult.txt)
```

If Phase 1 or Phase 2 reports any error, the semantic actions are skipped.
`ThreeAddressCode.txt` is then left empty and `TACResult.txt` gives the
reason.

## Output files

| File | Contents |
| --- | --- |
| `Token.txt`, `TokenPos.txt`, `Error.txt` | Phase 1 tokens, token positions and lexical errors |
| `ParsingTable.txt` | Productions with action symbols, the SDT text of each action, FIRST/FOLLOW sets and the LL(1) table |
| `ParseTrace.txt` | Stack, input, production, matches and every action executed, with the instructions it emits |
| `SyntaxErrors.txt` | Syntax errors with the panic-mode SCAN/POP recovery |
| `ParseResult.txt` | `ACCEPT` or `REJECT` |
| `ThreeAddressCode.txt` | Final numbered TAC, one instruction per line, starting at 100 and ending with `end` |
| `BackpatchLog.txt` | Every marker value, list created, merge and backpatch, in the order they happen |
| `TACResult.txt` | `TAC GENERATED: <n> instructions (<first>-<last>)` or `TAC NOT GENERATED: <reason>` |

## Results

| Input | Parse | TAC result |
| --- | --- | --- |
| `InputA.txt` | ACCEPT | `TAC GENERATED: 36 instructions (100-135)` |
| `InputB.txt` | ACCEPT | `TAC GENERATED: 15 instructions (100-114)` |
| `InputC.txt` | REJECT (1 error, POP recovery) | `TAC NOT GENERATED: syntax errors found` |

Every generated file for each input is kept in `outputs/InputA/`,
`outputs/InputB/` and `outputs/InputC/`. The expected outputs used by the
tests are in `tests/`.

## Submission checklist

- [x] Phase 1 lexer and Phase 2 table-driven parser extended, including
      panic-mode recovery.
- [x] Phase 2 grammar and table replaced with the Assignment 3 LL(1)
      grammar. The table is generated with 0 conflicts.
- [x] Semantic actions run as action symbols on the parse stack.
- [x] Function notation (`EntryPoint`, `Function`, `ArgList`, `Arg`),
      declarations and `::` are parsed but produce no TAC.
- [x] Instructions are stored in a self-implemented quadruple array
      numbered from 100. Backpatching fills the targets in that array.
- [x] makelist, merge, backpatch and newtemp are implemented without
      built-in data structures.
- [x] Inputs A and B match the expected TAC and `TACResult.txt` line for
      line.
- [x] Input C reports its syntax error and stops before TAC generation.
- [x] The Assignment 3 LL(1) SDT that the code implements is included
      as [`Phase3Docs/Assignment3_LL1_SDT.pdf`](Phase3Docs/Assignment3_LL1_SDT.pdf).
