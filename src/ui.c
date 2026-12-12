#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <raylib.h>
#define PSCALE 40 
#define KEYS_COUNT 16
#define FOREGROUND_COLOR WHITE
#define BACKGROUND_COLOR PURPLE
#define BUFFER_SIZE 4096
#define SAMPLE_RATE 44100
#define FREQ 880

static const int hexkeys[0x10] = 
{
	[0x1] = KEY_ONE,
	[0x2] = KEY_TWO,
	[0x3] = KEY_THREE,
	[0x4] = KEY_Q,
	[0x5] = KEY_W,
	[0x6] = KEY_E,
	[0x7] = KEY_A,
	[0x8] = KEY_S,
	[0x9] = KEY_D,
	[0xA] = KEY_Z,
	[0x0] = KEY_X,
	[0xB] = KEY_C,
	[0xC] = KEY_FOUR,
	[0xD] = KEY_R,
	[0xE] = KEY_F,
	[0xF] = KEY_V
}; 

static AudioStream audiostream;
static float buffer[BUFFER_SIZE] = {0};
static int sineindex = 0;

void shouldplay(bool flag){
	if(flag){
		ResumeAudioStream(audiostream);
		if(IsAudioStreamProcessed(audiostream)	){
			for (size_t i = 0; i < BUFFER_SIZE; ++i) {
				int wavelength = SAMPLE_RATE / FREQ;
				buffer[i] = sinf(sineindex * 2 * PI / wavelength);
				sineindex++;
				if(sineindex == wavelength) sineindex = 0;
			}
			UpdateAudioStream(audiostream, buffer, BUFFER_SIZE);
		}
	} else{
		PauseAudioStream(audiostream);
	}
}

void fillkeys(bool *arr, size_t size){
	for (size_t i = 0; i < (size > KEYS_COUNT ? KEYS_COUNT : size); ++i){
		arr[i] = IsKeyDown(hexkeys[i]);
	}
}

void createwin(size_t w, size_t h, const char *name){
	SetTraceLogLevel(LOG_ERROR);
	InitWindow(w * PSCALE, h * PSCALE, name);
	InitAudioDevice();
	SetAudioStreamBufferSizeDefault(BUFFER_SIZE);
	audiostream = LoadAudioStream(SAMPLE_RATE, 32, 1);
	PlayAudioStream(audiostream);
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
	ClearBackground(BACKGROUND_COLOR);
	for (size_t y = 0; y < rows; ++y){
		for(size_t x = 0; x < cols; ++x){
			p = arr[y * cols + x];
			if(p == true) DrawRectangle(x * PSCALE, y * PSCALE, PSCALE, PSCALE, FOREGROUND_COLOR); 
		} 
	}
	EndDrawing();
}

bool winshouldclose(void){ return WindowShouldClose(); }

void closewin(void){
	UnloadAudioStream(audiostream);
	CloseAudioDevice();
	CloseWindow();
}
