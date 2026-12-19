int volatile_blocks(void) {
  volatile int x;
  x = 1;
  x = 2;
  return x;
}
