#include "../include/disas.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define ARR_LEN(arr) (sizeof((arr)) / sizeof((arr)[0]))

int chip8_disassemble(uint16_t opcode, char *restrict buffer, size_t cap) {
  uint8_t n = opcode & 0x000f;
  uint8_t nn = opcode & 0x00ff;
  uint16_t nnn = opcode & 0x0fff;
  uint8_t x = (0x0f00 & opcode) >> 8;
  uint8_t y = (0x00f0 & opcode) >> 4;

  size_t ins_size = ARR_LEN(INSTRUCTIONS);
  size_t opr_size = sizeof(INSTRUCTIONS[0].operands);
  size_t len = cap;

  for (size_t i = 0; i < ins_size; i++) {
    Instruction ins = INSTRUCTIONS[i];
    if ((ins.mask & opcode) != ins.pattern) {
      continue;
    }

    int wr = snprintf(buffer, len, "%-5s", ins.mnemo);
    char *wr_buff = buffer;
    for (size_t i = 0; i < opr_size; i++) {
      if (wr < 0) {
        goto error_routine;
      }
      if ((size_t)wr > len) {
        goto error_routine;
      }

      len -= (size_t)wr;
      wr_buff += wr;
      switch (ins.operands[i]) {
      case '-':
        break;
      case 'x':
        wr = snprintf(wr_buff, len, "%s v%hhd", i ? "," : "", x);
        break;
      case 'y':
        wr = snprintf(wr_buff, len, "%s v%hhd", i ? "," : "", y);
        break;
      case '4':
        wr = snprintf(wr_buff, len, "%s %hhd", i ? "," : "", n);
        break;
      case '8':
        wr = snprintf(wr_buff, len, "%s %#.2x", i ? "," : "", nn);
        break;
      case 'c':
        wr = snprintf(wr_buff, len, "%s %#.3x", i ? "," : "", nnn);
        break;
      case 'i':
        wr = snprintf(wr_buff, len, "%s i", i ? "," : "");
        break;
      case 't':
        wr = snprintf(wr_buff, len, "%s dt", i ? "," : "");
        break;
      case 's':
        wr = snprintf(wr_buff, len, "%s ds", i ? "," : "");
        break;
      case 'f':
        wr = snprintf(wr_buff, len, "%s f", i ? "," : "");
        break;
      case 'b':
        wr = snprintf(wr_buff, len, "%s b", i ? "," : "");
        break;
      case '[':
        wr = snprintf(wr_buff, len, "%s [i]", i ? "," : "");
        break;
      case 'k':
        wr = snprintf(wr_buff, len, "%s k", i ? "," : "");
        break;
      case '0':
        wr = snprintf(wr_buff, len, "%s %#.4x", i ? "," : "", opcode);
        break;
      }
    }

    if (wr < 0) {
      goto error_routine;
    }
    if ((size_t)wr > len) {
      goto error_routine;
    }

    return EXIT_SUCCESS;
  }

error_routine:
  return EXIT_FAILURE;
}
