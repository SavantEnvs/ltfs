/* Leak detection is off by default for every fuzz target (leaks are not the bug class we fuzz for).
 * ASan and UBSan stay fully active. */
int __lsan_is_turned_off(void) { return 1; }
