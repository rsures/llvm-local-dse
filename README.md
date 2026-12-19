# llvm-local-dse

A small, from-scratch out-of-tree LLVM pass: local dead-store elimination,
written against the New Pass Manager and loaded into `opt` as a plugin.

## What it does

Within a single basic block, if a value is stored to a pointer and then
stored to again before anything reads it, the first store is dead thus removed. 

```c
int toy(void) {
  int x = 1;
  x = 2;
  return x;
}
```

```llvm
; before
define i32 @toy() {
  %1 = alloca i32, align 4
  store i32 1, ptr %1, align 4   ; <-- dead, nothing reads it before the next store
  store i32 2, ptr %1, align 4
  %2 = load i32, ptr %1, align 4
  ret i32 %2
}

; after
define i32 @toy() {
  %1 = alloca i32, align 4
  store i32 2, ptr %1, align 4
  %2 = load i32, ptr %1, align 4
  ret i32 %2
}
```

## Next steps

- **Smarter barriers.** Right now any `call`/`invoke` clears every tracked
  pointer, no exceptions. A real refinement: check the call's memory
  effects first and skip clearing for calls that are provably pure.
- **Consume real alias analysis.** Swap exact `Value*` identity for
  LLVM's existing `AAResults`, so two different pointers that 
  provably alias the same memory can be matched too, not just 
  literal same-pointer stores.
- **Cross-block reasoning** 

## Build

Requires LLVM (tested against Homebrew LLVM 23.1.7), CMake, and Ninja.

```
cmake -S . -B build -G Ninja -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build
```

## Run

Generate IR with `clang`, then run it through `opt` with the plugin loaded:

```
clang -Xclang -disable-O0-optnone -O0 -S -emit-llvm test/toy.c -o test/toy.ll
opt -load-pass-plugin=build/libDSEPass.so -passes="function(local-dse)" \
    -S test/toy.ll -o /dev/null
```

**Note:** `-Xclang -disable-O0-optnone` is required. Plain `clang -O0` marks
every function `optnone`, and the New Pass Manager's function-pass adaptor
unconditionally skips optimization passes on `optnone` functions - the pass
will silently do nothing without this flag.

## Tests

Verified with four  `.c` cases in `test/`: one positive
(`toy.c`, confirms the dead store is actually removed) and three negative
(`load_blocks.c`, `call_blocks.c`, `volatile_blocks.c`, each confirming a
different barrier correctly blocks elimination). Each is compiled to IR,
run through the plugin, and the before/after output is diffed to confirm
exactly the expected instructions change and nothing else.

See [`test/TESTS.md`](test/TESTS.md) for the full before/after IR and the
commands to reproduce them.
