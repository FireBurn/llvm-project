[[gnu::used]] float try_builtin_roundevenf(float x) {
  return __builtin_roundevenf(x);
}

[[gnu::used]] double try_builtin_roundeven(double x) {
  return __builtin_roundeven(x);
}

extern "C" void _start() {}
