void escape(int *p);

int call_blocks(void) {
  int x = 1;
  escape(&x);
  x = 2;
  return x;
}
