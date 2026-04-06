# MiniCompiler — Expression Compiler in C++17

> **Why build a compiler from scratch?**
> Working professionally on LLVM backends taught me the *machine* side of
> compilation. This project builds the *language* side — from raw source text
> all the way to optimized IR — so I understand the full pipeline that feeds
> into LLVM.

---

## Pipeline

```
Source code (.ml)
      │
      ▼
  ┌────────┐
  │ Lexer  │  → breaks source into tokens  (lexer.h / lexer.cpp)
  └────────┘
      │  vector<Token>
      ▼
  ┌────────┐
  │ Parser │  → builds Abstract Syntax Tree  (parser.h / parser.cpp)
  └────────┘
      │  Program (AST)
      ▼
  ┌─────────┐
  │ IRGen   │  → emits Three-Address Code IR  (codegen.h / codegen.cpp)
  └─────────┘
      │  IRProgram
      ▼
  ┌───────────┐
  │ Optimizer │  → constant folding + DCE  (optimizer.h / optimizer.cpp)
  └───────────┘
      │  IRProgram (optimized)
      ▼
  Optimized IR output
```

---

## Features

| Feature | Implementation |
|---|---|
| Lexer with line/col tracking | `Lexer::tokenize()` |
| Recursive descent parser | `Parser::parseTerm()`, `parseFactor()`, etc. |
| Operator precedence via grammar | Call chain: `parseTerm` → `parseFactor` → `parseUnary` → `parsePrimary` |
| AST with `std::variant` | `ExprVariant`, `StmtVariant` — type-safe, zero overhead |
| Tree ownership with `std::unique_ptr` | No manual memory management, no leaks |
| Visitor pattern via `std::visit` | `overloaded{}` pattern — same idea as LLVM's `RecursiveASTVisitor` |
| Three-address code IR | `IRInstr` — mirrors LLVM IR's single-assignment style |
| Constant folding | `Optimizer::runConstantFolding()` |
| Constant propagation | Embedded in constant folding pass |
| Dead code elimination | `Optimizer::runDeadCodeElimination()` |
| Fixpoint iteration | Passes run until no changes — same as LLVM pass manager |

---

## Language: MiniLang

```c
// Variable declarations
int x = 2 + 3 * 4;    // constant-folded to x = 14 at compile time
float y = 3.14;

// Control flow
if (x > 10) {
    x = x - 1;
} else {
    x = 0;
}

// Loops
int i = 0;
int sum = 0;
while (i < 5) {
    sum = sum + i;
    i = i + 1;
}

// Output
print(sum);
return sum;
```

---

## Constant Folding Demo

Input:
```c
int x = 2 + 3 * 4;
print(x);
```

**Before optimization** (6 IR instructions):
```
  t0 = 3 * 4
  t1 = 2 + t0
  x  = t1
  print x
```

**After optimization** (2 IR instructions):
```
  x = 14
  print 14
```

The entire arithmetic expression is evaluated at compile time.
Dead temporaries `t0` and `t1` are eliminated.

---

## Key Design Decisions

**1. `std::variant` for AST nodes instead of inheritance + virtual dispatch**
```cpp
using ExprVariant = std::variant<NumLitExpr, VarExpr, BinaryExpr, UnaryExpr, AssignExpr>;
```
- Zero virtual dispatch overhead
- Exhaustive pattern matching — compiler error if a case is missed
- Same principle as LLVM's `isa<>` / `dyn_cast<>` but standard C++17

**2. Recursive descent for operator precedence**
Grammar rules map directly to functions. The call chain encodes precedence:
```
parseExpr → parseAssign → parseOr → parseAnd → parseEquality
          → parseComparison → parseTerm → parseFactor → parseUnary → parsePrimary
```
Lower in the chain = tighter binding. `*` binds tighter than `+` because
`parseFactor()` calls `parseUnary()` and `parseTerm()` calls `parseFactor()`.

**3. Fixpoint iteration for optimization passes**
```cpp
bool changed = true;
while (changed) {
    changed  = runConstantFolding(prog);
    changed |= runDeadCodeElimination(prog);
}
```
Each pass may expose new opportunities for the next pass.
Constant folding creates constants → DCE can then remove the assignments.
This is exactly how LLVM's PassManager works.

**4. Single-assignment check before propagation**
Variables assigned more than once (loop variables) are never propagated —
prevents incorrect "folding" of loop-carried values.

---

## Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

Or directly:
```bash
g++ -std=c++17 -O2 -Iinclude src/*.cpp -o minicompiler
```

## Run

```bash
./minicompiler tests/test1.ml    # constant folding demo
./minicompiler tests/test2.ml    # while loop
./minicompiler tests/test3.ml    # if/else + mixed
echo "int x = 6 * 7; print(x);" | ./minicompiler  # stdin
```

---

## Connection to Professional LLVM Work

At C-DAC I worked on LLVM MachineFunctionPasses — operating on
`MachineInstr` after instruction selection. This project builds everything
that comes *before* that stage:

```
This project:                     C-DAC work:
Source → Lexer → Parser →         ... → SelectionDAG →
AST → IRGen → Optimizer →         MachineInstr → MachineFunctionPass →
Three-Address IR                  Target Assembly
```

Writing both ends of the pipeline gives a complete understanding of
how source code becomes machine instructions.
