#include <time.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "ui.h"

#define MEM_MAX_SIZE 4096
#define FONT_ROWS 16
#define FONT_COLS 5
#define START_ADDR 0x200
#define F_START_ADDR 0x050
#define ROM_MAX_SIZE 3584
#define DISPLAY_ROWS 32
#define DISPLAY_COLS 64
#define OPS_PER_FRAME 12
#define STCK_MAX_SIZE 16
#define KEYS_COUNT 16

typedef enum{
	FDE_OK,
	FDE_COULD_NOT_OPEN_FILE,
	FDE_COULD_NOT_READ_FILE_SIZE,
	FDE_FILE_TOO_LARGE,
	FDE_COULD_NOT_READ_FILE,
	FDE_EMPTY_FILE,
	FDE_UNKNOWN_INSTRUCTION,
	FDE_STACK_OVERFLOW,
	FDE_STACK_UNDERFLOW,
	FDE_OUT_OF_MEMORY_BOUNDARY,
	FDE_INVALID_KEY,

	FDE_COUNT
} fde_err;

const char* errmsgs[FDE_COUNT] = {
	[FDE_OK] = "no error",
	[FDE_COULD_NOT_OPEN_FILE] = "could not open file",
	[FDE_COULD_NOT_READ_FILE_SIZE] = "could not read file size",
	[FDE_FILE_TOO_LARGE] = "file too large",
	[FDE_COULD_NOT_READ_FILE] = "could not read file",
	[FDE_EMPTY_FILE] = "empty file",
	[FDE_UNKNOWN_INSTRUCTION] = "unknown instruction",
	[FDE_STACK_OVERFLOW] = "stack overflow",
	[FDE_STACK_UNDERFLOW] = "stack underflow",
	[FDE_OUT_OF_MEMORY_BOUNDARY] = "out of memory boundary",
	[FDE_INVALID_KEY] = "invalid key"
};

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
	uint8_t mem[MEM_MAX_SIZE];
	uint16_t pc;
	uint16_t i;
	// sound timer
	uint8_t stimer;
	// delay timer
	uint8_t dtimer;
	uint8_t registers[16];
	uint16_t stck[STCK_MAX_SIZE];
	int8_t stckt;
	bool display[DISPLAY_ROWS][DISPLAY_COLS];
	bool keypad[KEYS_COUNT];
	bool shouldwait;

	uint16_t currinstr;
	uint16_t currpc;
} chip8;

bool stckisfull(chip8 *machine){
	return machine->stckt == STCK_MAX_SIZE - 1;
}

bool stckisempty(chip8 *machine){
	return machine->stckt == -1;
}

uint16_t stckpop(chip8 *machine){
	if(stckisempty(machine)) return -1;

	uint16_t value = machine->stck[machine->stckt];

	machine->stckt--;

	return value;
}

int8_t stckpush(chip8 *machine, uint16_t value){
	if(stckisfull(machine)) return -1;

	machine->stck[++machine->stckt] = value;

	return 0;
}

void clearscr(chip8 *machine){
	for (size_t row = 0; row < DISPLAY_ROWS ; ++row) {
		for (size_t col = 0; col < DISPLAY_COLS; ++col) {
			machine->display[row][col] = false;
		}
	}
}

fde_err load_rom(char *filename, chip8 *instance){
	fde_err code = FDE_OK;

	FILE *f = fopen(filename, "rb");
	if(!f) return FDE_COULD_NOT_OPEN_FILE;

	// sets cursor to the end of the file
	if(fseek(f, 0, SEEK_END) != 0) { code = FDE_COULD_NOT_READ_FILE_SIZE; goto cleanup; } 
	long pos = ftell(f);
	if(pos == -1){ code = FDE_COULD_NOT_READ_FILE_SIZE; goto cleanup; }
	size_t size = (size_t) pos;
	if(size == 0){ code = FDE_EMPTY_FILE; goto cleanup; } 
	if(size > ROM_MAX_SIZE){ code = FDE_FILE_TOO_LARGE; goto cleanup; }
	// sets cursor to the beggining of the file
	if(fseek(f, 0, SEEK_SET) != 0) { code = FDE_COULD_NOT_READ_FILE; goto cleanup; }
	size_t read = fread(&instance->mem[START_ADDR], sizeof(uint8_t), size, f);

	if(read != size){ code = FDE_COULD_NOT_READ_FILE; goto cleanup; }

cleanup:
	fclose(f);
	return code;
}

void init_chip8(chip8* instance){
	instance->pc = START_ADDR;
	instance->stckt = -1;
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

fde_err executeop(chip8 *machine){
	machine->currpc = machine->pc;

	uint8_t nibble1, nibble2, nibble3, nibble4, nibble_nn;
	uint16_t nibble_nnn;

	if(machine->pc + 1 >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY;

	// 0000 0000 0000 0000
	uint16_t pair = 0;
	// ffff ffff 
	uint8_t fb = machine->mem[machine->pc];
	// ssss ssss
	uint8_t sb = machine->mem[machine->pc + 1];
	// 0000 0000 ffff ffff
	pair = fb; 
	// ffff ffff 0000 0000
	pair = pair << 8;
	// ffff ffff ssss ssss
	pair = pair | sb;
	machine->currinstr = pair;
	machine->pc += 2;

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
	switch(nibble1){
		case 0x0:
			switch(nibble_nnn){
				// clear the screen
				case 0x0E0:
					clearscr(machine);
					break;
				case 0x0EE:{
					// pop the last address from the stack and set the PC to it
					int16_t value = stckpop(machine);
					if(value == -1) return FDE_STACK_UNDERFLOW;
					machine->pc = value;
					break;
				}
				default:
					return FDE_UNKNOWN_INSTRUCTION;
			}
			break;
		case 0x1:
			// jump to NNN
			machine->pc = nibble_nnn;
			break;
			case 0x2:{
			// call NNN subroutine, but first push the current pc to the stack
			int8_t value = stckpush(machine, machine->pc);
			if(value == -1) return FDE_STACK_OVERFLOW;
			machine->pc = nibble_nnn;
			break;
		}
		case 0x3:
			// 3XNN
			// skips one instruction if VX is equal to NN
			if(machine->registers[nibble2] == nibble_nn) machine->pc += 2;
			break;
		case 0x4:
			// 4XNN
			// skips one instruction if VX is NOT equal to NN
			if(machine->registers[nibble2] != nibble_nn) machine->pc += 2;
			break;
		case 0x5:
			// 5XY0
			// skips one instruction if values in VX and VY are equal
			if(machine->registers[nibble2] == machine->registers[nibble3]) machine->pc += 2;
			break;
		case 0x6:
			// 6XNN
			// set register VX to the value NN
			machine->registers[nibble2] = nibble_nn;
			break;

		case 0x7:
			// add the value NN to register VX
			machine->registers[nibble2] += nibble_nn;
			break;
		case 0x8:
			// logical and arithmetic instructions
			// 8XY*
			switch(nibble4){
				// 8XY0
				// VX is set to the value of VY
				case 0x0:
					machine->registers[nibble2] = machine->registers[nibble3];
					machine->registers[0xF] = 0;
					break;
				// 8XY1
				// binary OR
				case 0x1:
					machine->registers[nibble2] = machine->registers[nibble2] | machine->registers[nibble3];
					machine->registers[0xF] = 0;
					break;
				// 8XY2
				// binary AND
				case 0x2:
					machine->registers[nibble2] = machine->registers[nibble2] & machine->registers[nibble3];
					machine->registers[0xF] = 0;
					break;
				// 8XY3
				// logical XOR
				case 0x3:
					machine->registers[nibble2] = machine->registers[nibble2] ^ machine->registers[nibble3];
					break;
				// 8XY4
				// add
				// VX is set to the value of VX + VY
				// if the result larger than 255 VF is set to 1 otherwise 0
				case 0x4:{
					uint16_t sum = machine->registers[nibble2] + machine->registers[nibble3];
					machine->registers[nibble2] = sum & 0x00FF;
					machine->registers[0xF] = sum > 255 ? 1 : 0;
					break;
				}
				// 8XY5
				// subtract
				// sets VX to the result of VX - VY.
				case 0x5:{
					uint8_t isxlargeroreq = machine->registers[nibble2] >= machine->registers[nibble3];
					machine->registers[nibble2] = (machine->registers[nibble2] - machine->registers[nibble3]) & 0x00FF;
					machine->registers[0xF] = isxlargeroreq;
					break;
				}
				// 8XY7
				// subtract
				// sets VX to the result of VY - VX
				case 0x7:{
					uint8_t isylargeroreq = machine->registers[nibble3] >= machine->registers[nibble2];
					machine->registers[nibble2] = (machine->registers[nibble3] - machine->registers[nibble2]) & 0x00FF;
					machine->registers[0xF] = isylargeroreq;
					break;
				}
				// 8XY6
				// shift to the right 
				case 0x6:{
					uint8_t temp = machine->registers[nibble3];
					machine->registers[nibble2] = temp >> 1;
					machine->registers[0xF] = temp & 0x1;
					break;
				}
				case 0xE:{
					uint8_t temp = machine->registers[nibble3];
					machine->registers[nibble2] = (temp << 1) & 0x00FF;
					machine->registers[0xF] = temp >> 7;
					break;
				}
				default:
					return FDE_UNKNOWN_INSTRUCTION;
			}
			break;
		// 9XY0
		// skips one instruction if values in VX and VY are NOT equal
		case 0x9:
			if(machine->registers[nibble2] != machine->registers[nibble3]) machine->pc += 2;
			break;
		case 0xA:
			// set the I register to the value NNN
			machine->i = nibble_nnn;
			break;
		// jump to NNN + V0 address
		case 0xB:
			if(nibble_nnn + machine->registers[0x0] >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY;
			machine->pc = nibble_nnn + machine->registers[0x0];
			break;
		case 0xC:{
			uint8_t value = rand() & 0x00FF;
			machine->registers[nibble2] = value & nibble_nn;
			break;
		}
		case 0xD: {
			// display 
			uint8_t x, y;
			uint8_t currb;
			uint8_t mask = 0x80;
			// cols and rows must be a power of two.
			x = machine->registers[nibble2] & (DISPLAY_COLS - 1);
			y = machine->registers[nibble3] & (DISPLAY_ROWS - 1);
			machine->registers[0xF] = 0;
			
			for(size_t n = 0; n < nibble4; ++n){
				mask = 0x80;
				if(machine->i + n >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY;
				currb = machine->mem[machine->i + n];
				if(y + n >= DISPLAY_ROWS) break;
				for (size_t bi = 0; bi < 8; ++bi) {
					if(x + bi >= DISPLAY_COLS) break; 
					if((currb & mask)){
						if(machine->display[y + n][x + bi]){
							machine->registers[0xF] = 0x1; 
						}
						machine->display[y + n][x + bi] = machine->display[y + n][x + bi] ^ 0x1;
					}
					mask = mask >> 1;
				}
			}
			machine->shouldwait = true;
			break;
		}
		case 0xE:
			switch(nibble4){
				// EX9E
				case 0xE:
					if(machine->registers[nibble2] > 0xF) return FDE_INVALID_KEY;
					if(machine->keypad[machine->registers[nibble2]]) machine->pc+= 2;
					break;
				// EXA1
				case 0x1:
					if(!machine->keypad[machine->registers[nibble2]]) machine->pc+= 2; 
					break;
				default:
					return FDE_UNKNOWN_INSTRUCTION;
			}
			break;
		case 0xF:
			switch(nibble_nn){
				// FX55
				// store registers to memory
				case 0x55:
					for (size_t v = 0; v <= nibble2; ++v){
						if((machine->i + v) >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY; 
						machine->mem[machine->i + v] = machine->registers[v];
					}
					machine->i += nibble2 + 1;
					break;
				case 0x65:
					for (size_t v = 0; v <= nibble2; ++v){
						if((machine->i + v) >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY; 
						machine->registers[v] = machine->mem[machine->i + v];
					}
					machine->i += nibble2 + 1;
					break;
				// FX33
				// It takes the number in VX (which is one byte, so it can be any number from 0 to 255) 
				// and converts it to three decimal digits, storing these digits in memory at the address 
				// in the index register I.
				case 0x33:{
					uint32_t v = machine->registers[nibble2] & 0x000FF;
					uint32_t ones_mask = 0x00F00;
					uint32_t tens_mask = 0x0F000;
					uint32_t hunds_mask = 0xF0000;
					for(size_t i = 0; i < 8; ++i){
						if(((v & ones_mask) >> 8) > 4) v = v + 0x300;
						if(((v & tens_mask) >> 12) > 4) v = v + 0x3000;
						if(((v & hunds_mask) >> 16) > 4) v = v + 0x30000;

						v = v << 1;
					}
					
					if(machine->i + 2 >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY;
					machine->mem[machine->i] = (v & hunds_mask) >> 16;
					machine->mem[machine->i + 1] = (v & tens_mask) >> 12;
					machine->mem[machine->i + 2] = (v & ones_mask) >> 8;

					break;
				}
				// sets VX to the current value of the delay timer
				case 0x07:
					machine->registers[nibble2] = machine->dtimer;
					break;
				// sets the delay timer to the value in VX
				case 0x15:
					machine->dtimer = machine->registers[nibble2];
					break;
				// FX18
				// sets the sound timer to the value in VX
				case 0x18:
					machine->stimer = machine->registers[nibble2];
					break;
				// FX29
				// register I is set to the address of the hexadecimal character in VX
				case 0x29:
					machine->i = F_START_ADDR + ((machine->registers[nibble2] & 0xF) * FONT_COLS);
					break;
				case 0x0A:
					for (size_t i = 0; i < KEYS_COUNT; ++i) {
						if(machine->keypad[i]){ 
							machine->registers[nibble2] = i & 0x00FF; 
							return FDE_OK; 
						} 
					}
					machine->pc -= 2;
					break;
				case 0x1E:
					if(machine->i + machine->registers[nibble2] >= MEM_MAX_SIZE) return FDE_OUT_OF_MEMORY_BOUNDARY;
					machine->i += machine->registers[nibble2]; 
					break;
				default:
					return FDE_UNKNOWN_INSTRUCTION;	
			}
			break;
		default:
			return FDE_UNKNOWN_INSTRUCTION;
	}

	return FDE_OK;
}

void decrementtimers(chip8 *machine){
	if(machine->stimer > 0) machine->stimer--;
	if(machine->dtimer > 0) machine->dtimer--;
}

const char *errtostr(fde_err code){
	const char* errstr;
	if(code >= 0 && code < FDE_COUNT){
		errstr = errmsgs[code];
		if(errstr != NULL) return errstr;
	}

	return "unknown error";
}
void printerrmsg(const chip8 *machine, fde_err code){
	if(code == FDE_OK) return;
	if(machine == NULL){
		fprintf(stderr, "err: %s\n", errtostr(code));

		return;
	}
	
	fprintf(stderr, "err: %s\tpc: 0x%04x\tinstruction: 0x%04x\n", errtostr(code), machine->currpc, machine->currinstr);
}

int main(int argc, char *argv[]){
	if(argc < 2){
		fprintf(stderr, "Usage: ./program <filename>\n");

		return 1;
	}

	// By default, rand() gives the same sequence of numbers each time you run the program. 
	// To get different results on every run, you can also use srand() to set a "starting point" (called a seed).
	srand(time(NULL));
	chip8 machine = {0};
	fde_err err = FDE_OK;
	err = load_rom(argv[1], &machine);
	if(err != FDE_OK){
		goto endpwithoutdeinit;
	}
	init_font(&machine);
	init_chip8(&machine);
	createwin(DISPLAY_COLS, DISPLAY_ROWS, "CHIP-8");

	while(!winshouldclose()){
		shouldplay(machine.stimer > 0);
		fillkeys(machine.keypad, KEYS_COUNT);
		for (size_t i = 0; i < OPS_PER_FRAME; ++i) {
			if(machine.shouldwait) break;
			err = executeop(&machine); 
			if(err != FDE_OK) goto endp;
		}
		decrementtimers(&machine);
		drawgrid(machine.display[0], DISPLAY_ROWS, DISPLAY_COLS);
		machine.shouldwait = false;
	}

endp:
	closewin();
	printerrmsg(&machine, err);
	return err;
endpwithoutdeinit:
	printerrmsg(NULL, err);
	return err;
}


