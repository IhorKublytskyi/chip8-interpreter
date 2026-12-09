#include "ui.h"
#include <stdio.h>
#include <raylib.h>
#define PSCALE 40 

void createwin(size_t w, size_t h, const char *name){
	InitWindow(w * PSCALE, h * PSCALE, name);

	SetTargetFPS(60);
}
// 0 1 2 3 4 5 6 
// # # # # # # # 0    ← y = 0
// # # # # # # # 1    ← y = 1
// # # # @ # # # 2    ← y = 2
// # # # # # # # 3
// # # # # # # # 4
// # # # # # # # 5
//
// y * cols + x
// y = 0 cols = 7 x = 0  
// 0 * 7 + 6 = 6
void drawgrid(const bool *arr, size_t rows, size_t cols){
	bool p;
	
	BeginDrawing();
	ClearBackground(RED);
	for (size_t y = 0; y < rows; ++y){
		for(size_t x = 0; x < cols; ++x){
			p = arr[y * cols + x];
			if(p == true) DrawRectangle(x * PSCALE, y * PSCALE, PSCALE, PSCALE, WHITE); 
		} 
	}
	EndDrawing();
}

bool winshouldclose(void){ return WindowShouldClose(); }

void closewin(void){
	CloseWindow();
}
