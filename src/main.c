#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define FONT_ROWS 16
#define FONT_COLS 5
#define START_ADDR 0x200
#define F_START_ADDR 0x050
#define ROM_MAX_SIZE 3584
#define DISPLAY_ROWS 32
#define DISPLAY_COLS 64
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
	bool display[DISPLAY_ROWS][DISPLAY_COLS];
	bool keypad[16];
} chip8;

void clearscr(chip8 *machine){
	for (size_t row = 0; row < DISPLAY_ROWS ; ++row) {
		for (size_t col = 0; col < DISPLAY_COLS; ++col) {
			machine->display[row][col] = false;
		}
	}
}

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

void displaymem(chip8 *machine){
	for(size_t row = 0; row < DISPLAY_ROWS; ++row){
		for(size_t col = 0; col < DISPLAY_COLS; ++col){
			if(machine->display[row][col] == true){
				printf("_");
			} else{
				printf("#");
			}
		}
		printf("\n");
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
	
	//int counter = 4;
	while(true){
		uint8_t nibble1, nibble2, nibble3, nibble4, nibble_nn;
		uint16_t nibble_nnn;

		// 0000 0000 0000 0000
		uint16_t pair = 0;
		// ffff ffff 
		uint8_t fb = machine.mem[machine.pc];
		printf("fb: %02x\n", fb);
		// ssss ssss
		uint8_t sb = machine.mem[machine.pc + 1];
		printf("sb: %02x\n", sb);
		// 0000 0000 ffff ffff
		pair = fb; 
		// ffff ffff 0000 0000
		pair = pair << 8;
		// ffff ffff ssss ssss
		pair = pair | sb;
		machine.pc += 2;

		// F - first nibble 
		// X - second 
		// Y - third 
		// N - fourth 
		// NN - third and fourth 
		// NNN - second,third and fourth
		nibble1 = pair >> 12;
		nibble2 = (pair & 0x0F00) >> 8;
		nibble3 = (pair & 0x00F0) >> 4;
		nibble4 = pair & 0x000F;
		nibble_nn = pair & 0x00FF;
		nibble_nnn = pair & 0x0FFF;

		//printf("pair: %02x\n", pair);
		//printf("nibble1: %01x\n", nibble1);
		//printf("nibble2: %01x\n", nibble2);
		//printf("nibble3: %01x\n", nibble3);
		//printf("nibble4: %01x\n", nibble4);
		//printf("nibble_nn: %02x\n", nibble_nn);
		//printf("nible_nnn: %03x\n", nibble_nnn);

		//counter--;
		switch(nibble1){
			case 0x0:
				switch(nibble4){
					// clear the screen
					case 0x0:
						clearscr(&machine);
					break;
				}
				break;
			case 0x1:
				if(machine.pc - 2 == nibble_nnn) { displaymem(&machine); return 0;}

				// jump to NNN
				machine.pc = nibble_nnn;
				break;
			case 0x6:
				// set register VX to the value NN
				machine.registers[nibble2] = nibble_nn;
				break;
			case 0x7:
				// add the value NN to register VX
				machine.registers[nibble2] += nibble_nn;
				break;
			case 0xA:
				// set the I register to the value NNN
				machine.i = nibble_nnn;
				break;
			case 0xD: {
				uint8_t x, y;
				uint8_t currb;
				uint8_t mask = 0x80;
				x = machine.registers[nibble2] & 63;
				y = machine.registers[nibble3] & 31;
				machine.registers[0xF] = 0;

				for(size_t n = 0; n < nibble4; ++n){
					mask = 0x80;
					currb = machine.mem[machine.i + n];
					if(y + n >= DISPLAY_ROWS) break;
					for (size_t bi = 0; bi < 8; ++bi) {
						if(x + bi >= DISPLAY_COLS) break; 
						if((currb & mask)){
							if(machine.display[y + n][x + bi]){
								machine.registers[0xF] = 0x1; 
							}
							machine.display[y + n][x + bi] = machine.display[y + n][x + bi] ^ 0x1;
						}
						mask = mask >> 1;
					}
				} 
				break;
			}
			default:
				fprintf(stderr, "unknown instruction: %1X\n", nibble1);
				return 1;
		}
	}
	
	displaymem(&machine);
	return 0;
}
