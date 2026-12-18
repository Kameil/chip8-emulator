#include "chip8.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

const uint8_t fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

void chip8_cycle(Chip8 *c8) {
    // fetch
    uint16_t opcode = (c8->memory[c8->pc] << 8) | c8->memory[c8->pc + 1];
    c8->pc += 2;

    uint8_t x = (opcode & 0x0F00) >> 8;
    uint8_t y = (opcode & 0x00F0) >> 4;
    uint8_t n = (opcode & 0x000F);
    uint8_t nn = (opcode & 0x00FF);
    uint16_t nnn = (opcode & 0x0FFF);

    // execute instruction
    switch (opcode & 0xF000) {
    case 0x0000:
        if (opcode == 0x00E0) {
            memset(c8->display, 0, sizeof(c8->display));
        }
        break;
    case 0x1000:
        c8->pc = nnn; // 1NNN: Jump para NNN
        break;
    case 0x6000: // 6XNN: VX = NN
        c8->V[x] = nn;
        break;

    // contidional
    // if condition
    case 0x3000: // 3XNN
        if (c8->V[x] == nn)
            c8->pc += 2;
        break;
    // not if condition
    case 0x4000: // 4XNN
        if (c8->V[x] != nn)
            c8->pc += 2;
        break;
    case 0x5000:

    case 0x7000: // 7XNN: VX += NN
        c8->V[x] += nn;
        break;
    case 0xA000: // ANNN: I = NNN
        c8->I = nnn;
        break;
    case 0xD000: {
        uint8_t x_pos = c8->V[x] % 64;
        uint8_t y_pos = c8->V[y] % 32;

        c8->V[0xF] = 0;

        for (int row = 0; row < n; row++) {
            uint8_t sprite_byte = c8->memory[c8->I + row];
            for (int col = 0; col < 8; col++) {
                // check current bit if it is 1
                if ((sprite_byte & (0x80 >> col)) != 0) {
                    int px = x_pos + col;
                    int py = y_pos + row;

                    if (px < 64 && py < 32) {
                        int idx = py * 64 + px;
                        if (c8->display[idx] == 1) {
                            c8->V[0xF] = 1; // colisao
                        }
                        c8->display[idx] ^= 1; // (XOR)
                    }
                }
            }
        }
        break;
    }
    default:
        printf("Opcode desconhecido 0x%04X\n", opcode);
        break;
    }
}

void print_display(Chip8 *c8) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
            printf("%s", c8->display[y * 64 + x] ? "██" : "  ");
        }
        printf("\n");
    }
}

// open room with 0x200
static bool open_ch8(Chip8 *c8, const char *filename) {
    FILE *rom = fopen(filename, "rb");
    if (!rom) {
        return false;
    }
    fread(&c8->memory[0x200], 1, 4096 - 0x200, rom);
    fclose(rom);
    return true;
}

int main() {
    Chip8 c8;
    memset(&c8, 0, sizeof(Chip8));
    c8.pc = 0x200;

    if (!open_ch8(&c8, "ibm-logo.ch8")) {
        printf("Error in Room opening\n");
        return 1;
    }

    // try fetch
    for (int i = 0; i < 20; i++) {
        chip8_cycle(&c8);
    }
    print_display(&c8);
    return 0;
}
