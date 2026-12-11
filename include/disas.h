#ifndef DISAS_H
#define DISAS_H 1

#include <stddef.h>
#include <stdint.h>

/* type defs */
typedef struct Instruction {
  uint16_t mask;
  uint16_t pattern;
  char *mnemo;
  char operands[3];
} Instruction;

/* Operands encoding:
 * - - no operands
 * x - x operand, masked with 0x0f00
 * y - y operand, masked with 0x00f0
 * 4 - n (4 bits) operand, masked with 0x000f
 * 8 - nn (8 bits) operand, masked with 0x00ff
 * c - nnn (hex c bits) operand, masked with 0x0fff
 * i - i register
 * t - t register
 * s - s register
 * f - i register set to font char
 * b - bcd
 * [ - indirect addressing from i register
 * k - key press
 * 0 - V0 register
 * */
static const Instruction INSTRUCTIONS[35] = {
    {.mask = 0xffff, .pattern = 0x00e0, .mnemo = "cls", .operands = {'-'}},
    {.mask = 0xffff, .pattern = 0x00ee, .mnemo = "ret", .operands = {'-'}},

    {.mask = 0xf0ff, .pattern = 0xf007, .mnemo = "ld", .operands = {'x', 't'}},
    {.mask = 0xf0ff, .pattern = 0xf00a, .mnemo = "ld", .operands = {'x', 'k'}},
    {.mask = 0xf0ff, .pattern = 0xf015, .mnemo = "ld", .operands = {'t', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf018, .mnemo = "ld", .operands = {'s', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf01e, .mnemo = "add", .operands = {'i', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf029, .mnemo = "ld", .operands = {'f', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf033, .mnemo = "ld", .operands = {'b', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf055, .mnemo = "ld", .operands = {'[', 'x'}},
    {.mask = 0xf0ff, .pattern = 0xf065, .mnemo = "ld", .operands = {'x', '['}},
    {.mask = 0xf0ff, .pattern = 0xe09e, .mnemo = "skp", .operands = {'x'}},
    {.mask = 0xf0ff, .pattern = 0xe0a1, .mnemo = "sknp", .operands = {'x'}},

    {.mask = 0xf00f, .pattern = 0x9000, .mnemo = "sne", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8000, .mnemo = "ld", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8001, .mnemo = "or", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8002, .mnemo = "and", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8003, .mnemo = "xor", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8004, .mnemo = "add", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8005, .mnemo = "sub", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x8006, .mnemo = "shr", .operands = {'x', 'y'}},
    {.mask = 0xf00f,
     .pattern = 0x8007,
     .mnemo = "subn",
     .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x800e, .mnemo = "shl", .operands = {'x', 'y'}},
    {.mask = 0xf00f, .pattern = 0x5000, .mnemo = "se", .operands = {'x', 'y'}},

    {.mask = 0xf000,
     .pattern = 0xd000,
     .mnemo = "drw",
     .operands = {'x', 'y', '4'}},
    {.mask = 0xf000, .pattern = 0xc000, .mnemo = "rnd", .operands = {'x', '8'}},
    {.mask = 0xf000, .pattern = 0xb000, .mnemo = "jp", .operands = {'0', 'c'}},
    {.mask = 0xf000, .pattern = 0xa000, .mnemo = "ld", .operands = {'i', 'c'}},
    {.mask = 0xf000, .pattern = 0x7000, .mnemo = "add", .operands = {'x', '8'}},
    {.mask = 0xf000, .pattern = 0x6000, .mnemo = "ld", .operands = {'x', '8'}},
    {.mask = 0xf000, .pattern = 0x4000, .mnemo = "sne", .operands = {'x', '8'}},
    {.mask = 0xf000, .pattern = 0x3000, .mnemo = "se", .operands = {'x', '8'}},
    {.mask = 0xf000, .pattern = 0x2000, .mnemo = "call", .operands = {'c'}},
    {.mask = 0xf000, .pattern = 0x1000, .mnemo = "jp", .operands = {'c'}},
    {.mask = 0x0000, .pattern = 0x0000, .mnemo = "data", .operands = {'-'}},
};

extern int chip8_disassemble(uint16_t opcode, char *restrict buffer,
                             size_t cap);
#endif // !DISAS_H
