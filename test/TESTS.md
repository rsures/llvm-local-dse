# Test cases 

Simple cases to test one postive and three negative; each testing a different barrier

## `toy.c` : positive case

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

## `load_blocks.c` : negative case, load barrier

```c
int load_blocks(void) {
  int x = 1;
  int y = x;
  x = 2;
  return y;
}
```

```llvm
; before AND after - identical, the pass makes no change
define i32 @load_blocks() {
  %1 = alloca i32, align 4
  %2 = alloca i32, align 4
  store i32 1, ptr %1, align 4   ; survives: read by the next instruction
  %3 = load i32, ptr %1, align 4 ; <-- this load clears tracking for %1
  store i32 %3, ptr %2, align 4
  store i32 2, ptr %1, align 4   ; not treated as redundant - %1's tracking was cleared
  %4 = load i32, ptr %2, align 4
  ret i32 %4
}
```

## `call_blocks.c` :  negative case, call barrier

```c
void escape(int *p);

int call_blocks(void) {
  int x = 1;
  escape(&x);
  x = 2;
  return x;
}
```

```llvm
; before AND after - identical, the pass makes no change
define i32 @call_blocks() {
  %1 = alloca i32, align 4
  store i32 1, ptr %1, align 4        ; survives: escape() may read through %1
  call void @escape(ptr noundef %1)   ; <-- any call clears all tracked pointers
  store i32 2, ptr %1, align 4
  %2 = load i32, ptr %1, align 4
  ret i32 %2
}

declare void @escape(ptr noundef)
```

## `volatile_blocks.c` :  negative case, volatile barrier

```c
int volatile_blocks(void) {
  volatile int x;
  x = 1;
  x = 2;
  return x;
}
```

```llvm
; before AND after - identical, the pass makes no change
define i32 @volatile_blocks() {
  %1 = alloca i32, align 4
  store volatile i32 1, ptr %1, align 4   ; <-- volatile: never a removal candidate, never erased
  store volatile i32 2, ptr %1, align 4   ; <-- also volatile: not tracked as a future candidate either
  %2 = load volatile i32, ptr %1, align 4
  ret i32 %2
}
```

Without the volatile check, the first store would have been wrongly
matched as dead by the second one. Volatility does not follow the 
"same pointer, no load/call in between" pattern. 

## Running all four and comparing before/after

```
for f in toy load_blocks call_blocks volatile_blocks; do
  clang -Xclang -disable-O0-optnone -O0 -S -emit-llvm test/$f.c -o test/$f.ll
  opt -load-pass-plugin=build/libDSEPass.so -passes="function(local-dse)" \
      -S test/$f.ll -o test/${f}_out.ll
  diff test/$f.ll test/${f}_out.ll
done
```

