#ifndef UI_H
#define UI_H
#include <stdlib.h>
#include <stdbool.h>

void shouldplay(bool flag);
void createwin(size_t w, size_t h, const char *name);
void drawgrid(const bool *arr, size_t rows, size_t cols);
bool winshouldclose(void);
void closewin(void);
void fillkeys (bool *arr, size_t size);
#endif
