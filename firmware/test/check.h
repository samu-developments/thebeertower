#pragma once
#include <cstdio>
#include <cstdlib>
inline int failures = 0;
#define CHECK(cond, ...) do { bool ok_ = (cond); printf("%s  ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); failures += !ok_; } while (0)
inline int done() { printf(failures ? "%d FAILED\n" : "all passed\n", failures); return failures ? 1 : 0; }
