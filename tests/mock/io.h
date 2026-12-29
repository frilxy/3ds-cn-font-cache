#pragma once
#include <stdio.h>
#include <stdlib.h>
FILE *test_open(const char *path, const char *access);
void *test_alloc(size_t n);
#define fopen test_open
#define malloc test_alloc
