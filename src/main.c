#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#define FONT_ROWS 16
#define FONT_COLS 5
#define START_ADDR 0x200
#define F_START_ADDR 0x050
#define ROM_MAX_SIZE 3584

typedef enum {
	RET_OK,
	RET_COULD_NOT_OPEN_FILE,
	RET_COULD_NOT_READ_FILE_SIZE,
	RET_FILE_TOO_LARGE,
	RET_COULD_NOT_READ_FILE,
	RET_EMPTY_FILE
} retcode;

const uint8_t font[FONT_ROWS][FONT_COLS] = 
{
	{0xF0, 0x90, 0x90, 0x90, 0xF0}, // 0
	{0x20, 0x60, 0x20, 0x20, 0x70}, // 1
	{0xF0, 0x10, 0xF0, 0x80, 0xF0}, // 2
	{0xF0, 0x10, 0xF0, 0x10, 0xF0}, // 3
	{0x90, 0x90, 0xF0, 0x10, 0x10}, // 4
	{0xF0, 0x80, 0xF0, 0x10, 0xF0}, // 5
	{0xF0, 0x80, 0xF0, 0x90, 0xF0}, // 6
	{0xF0, 0x10, 0x20, 0x40, 0x40}, // 7
	{0xF0, 0x90, 0xF0, 0x90, 0xF0}, // 8
	{0xF0, 0x90, 0xF0, 0x10, 0xF0}, // 9
	{0xF0, 0x90, 0xF0, 0x90, 0x90}, // A
	{0xE0, 0x90, 0xE0, 0x90, 0xE0}, // B
	{0xF0, 0x80, 0x80, 0x80, 0xF0}, // C
	{0xE0, 0x90, 0x90, 0x90, 0xE0}, // D
	{0xF0, 0x80, 0xF0, 0x80, 0xF0}, // E
	{0xF0, 0x80, 0xF0, 0x80, 0x80}  // F
};



typedef struct{
	uint8_t mem[4096];
	uint16_t pc;
	uint16_t i;
	// sound timer
	uint8_t stimer;
	// delay timer
	uint8_t dtimer;
	uint8_t registers[16];
	uint16_t stck[16];
	int8_t stckl;
	bool display[32][64];
	bool keypad[16];
} chip8;

retcode load_rom(char *filename, chip8 *instance){
	retcode code = RET_OK;

	FILE *f = fopen(filename, "rb");
	if(!f) return RET_COULD_NOT_OPEN_FILE;

	// sets cursor to the end of the file
	if(fseek(f, 0, SEEK_END) != 0) { code = RET_COULD_NOT_READ_FILE_SIZE; goto cleanup; } 
	long pos = ftell(f);
	if(pos == -1){ code = RET_COULD_NOT_READ_FILE_SIZE; goto cleanup; }
	size_t size = (size_t) pos;
	if(size == 0){ code = RET_EMPTY_FILE; goto cleanup; } 
	if(size > ROM_MAX_SIZE){ code = RET_FILE_TOO_LARGE; goto cleanup; }
	// sets cursor to the beggining of the file
	if(fseek(f, 0, SEEK_SET) != 0) { code = RET_COULD_NOT_READ_FILE; goto cleanup; }
	size_t read = fread(&instance->mem[START_ADDR], sizeof(uint8_t), size, f);

	if(read != size){ code = RET_COULD_NOT_READ_FILE; goto cleanup; }

cleanup:
	fclose(f);
	return code;
}

void init_chip8(chip8* instance){
	instance->pc = START_ADDR;
	instance->stckl = -1;
}

void init_font(chip8 *instance){
	uint16_t counter = F_START_ADDR;

	for(size_t row = 0; row < FONT_ROWS; ++row){
		for(size_t col = 0; col < FONT_COLS; ++col){
			instance->mem[counter] = font[row][col];
			counter++;
		}
	}
}

int main(int argc, char *argv[]){
	if(argc < 2){
		fprintf(stderr, "Usage: ./program <filename>\n");

		return 1;
	}

	chip8 machine = {0};

	retcode code = load_rom(argv[1], &machine);
	if(code != RET_OK){
		fprintf(stderr, "code: %d\n", code);

		return 1;
	}
	init_font(&machine);
	init_chip8(&machine);


	return 0;
}
