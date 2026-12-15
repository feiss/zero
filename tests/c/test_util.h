#pragma once
#include <stdio.h>

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(cond) do { \
  tests_run++; \
  if (!(cond)) { \
    tests_failed++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
  } \
} while (0)

#define TEST_SUMMARY(name) do { \
  printf("%s: %d checks, %d failed\n", name, tests_run, tests_failed); \
  return tests_failed ? 1 : 0; \
} while (0)
