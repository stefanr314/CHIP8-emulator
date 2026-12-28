#include "../include/main.h"
#include "../include/chip8.h"
#include "../include/debug_view.h"
#include "../include/disas.h"
#include "../include/hud_debugger.h"
#include "../include/loader.h"
#include "../include/platform.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARR_LEN(arr) (sizeof((arr)) / sizeof((arr)[0]))

#define STATE_ACTIVE(host_state)                                               \
  ((host_state) == RUNNING || (host_state) == STEP_ONCE)

#define STATE_PAUSED(host_state) ((host_state) == PAUSED)
#define STATE_STEP_ONCE(host_state) ((host_state) == STEP_ONCE)

#define BP_i(addr) ((addr) >> 3)
#define BP_bit(addr) (1u << ((addr) & 7))

typedef enum {
  HUD = 0,
} Debuggers;

static const DebugViewConstructor DEBUG_CONSTRUCTORS[] = {
    [HUD] = hud_debugger_constructor};
/*
 * breakpoints array; each B of array holds 8 addresses of chip8 memory; to
 * check whether address has breakpoint on it firstly search for proper index of
 * array (divide by 8) and the find the right bit (i.e. address);
 * */
static uint8_t breakpoints[512] = {0};

static inline bool is_breakpoint(const uint16_t pc) {
  if (pc >= CHIP8_RAM_SIZE)
    return false;
  return breakpoints[BP_i(pc)] & BP_bit(pc);
}

static inline void set_breakpoint(const uint16_t addr) {
  if (addr >= CHIP8_RAM_SIZE)
    return;
  breakpoints[BP_i(addr)] |= BP_bit(addr);
}

static inline void clear_breakpoint(const uint16_t addr) {
  if (addr >= CHIP8_RAM_SIZE)
    return;

  breakpoints[BP_i(addr)] &= ~(BP_bit(addr));
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    (void)fprintf(stderr,
                  "Please provide the name of the rom file to be loaded. "
                  "The format is as follows: <exec_file> <rom_filename>.\n");
    return EXIT_FAILURE;
  }

  if (argc != 2) {
    (void)fprintf(stderr,
                  "Please provide only single rom file to be loaded.\n");
    return EXIT_FAILURE;
  }

  const char *filename = argv[1];

  Chip8 chip8;
  // load the config for chip8
  const Chip8Config chip8_config =
      CONFIG_PRESETS[ORIGINAL_CHIP8]; /* NOTE: hardcode it for now */

  const Debuggers debugger_const = HUD; // NOTE: hardcode it for now

  // init the chip8 to proper configuration
  (void)init_chip8(&chip8, &chip8_config);

  // load the rom in the memory
  size_t rom_size = 0;
  int not_loaded =
      load_rom_file(filename, &chip8.memory[chip8_config.entry_point_addr],
                    &rom_size, chip8_config.max_rom_size);
  if (not_loaded) {
    return EXIT_FAILURE;
  }

  // // loop through the loaded file until all bytes have been read
  char mnemo[50] = {0};
  size_t mn_sz = ARR_LEN(mnemo);
  printf("\n------------- DISASSEMBLY SECTION -------------\n");
  printf("\n%-16s%-16s%-16s\n", "Address", "Instruction", "Mnemo");
  for (; chip8.pc < rom_size + chip8_config.entry_point_addr; chip8.pc += 2) {
    memset((void *)mnemo, 0, mn_sz);
    uint16_t op =
        (uint16_t)(chip8.memory[chip8.pc] << 8) | (chip8.memory[chip8.pc + 1]);

    int st = chip8_disassemble(op, &mnemo[0], mn_sz);
    if (st) {
      printf("Error upon disassebling. Terminating the output.\n");
      break;
    }
    // print the format pc | op | mnemo
    printf("%#.4x\t\t%#.4x\t\t%s\n", chip8.pc, op, mnemo);
  }

  chip8.pc = (uint16_t)chip8_config.entry_point_addr;

  printf("\nLets play some games, shall we...\n");

  /* Start up the platform */
  Platform *platform =
      platform_create("CHIP8 - Emulator", chip8_config.screen_width,
                      chip8_config.screen_height, 15);
  if (!platform) {
    fprintf(stderr, "Error upon loading the platform for communication with "
                    "variety of hw subsystems. Terminating...\n");
    return EXIT_FAILURE;
  }

  /* init debugger */
  DebugView *debugger = DEBUG_CONSTRUCTORS[debugger_const]();
  if (!debugger) {
    fprintf(stderr, "Debugger failed to initialize.\n");
    return EXIT_FAILURE; // TODO: implement proceeding without deb
  }

  int exit_status = EXIT_SUCCESS;

  double dt_cpu = 1.0 / chip8_config.simulation_hz;
  double dt_timer = 1.0 / chip8_config.timer_hz;
  double accu_cpu = 0.0;
  double accu_timer = 0.0;

  const double MIN_FRAME_TIME =
      1.0 /
      chip8_config
          .display_refresh_rate; /* since VSYNC does not effect emulated guest
                                    screen bound this frame time too*/
  const double MAX_FRAME_TIME =
      5.0 * MIN_FRAME_TIME; /* Cap frame time to prevent spiral of death. */

  uint64_t prev = platform_get_ticks();
  uint64_t clock_frequency = platform_get_clock_frequency(platform);

  bool quit = false;

  PlatformEvent event = {.event_type = 0,
                         .key_index.index = 0}; /* make memory checkers happy */

  set_breakpoint(0x200);
  HostState host_state =
      (is_breakpoint(chip8.pc) || is_breakpoint(chip8.pc + 1)) ? PAUSED
                                                               : RUNNING;
  /* game loop */
  while (!quit) {

    /* check events */
    while (platform_poll_event(&event)) {
      if (event.event_type == EMULATOR_QUIT_EVENT) {
        quit = true;
      } else if (event.event_type == KEY_PRESSED_EVENT) {
        chip8.keyboard[event.key_index.index] = 1;
      } else if (event.event_type == KEY_RELEASED_EVENT) {
        chip8.keyboard[event.key_index.index] = 0;
      } else if (event.event_type == DEBUG_EVENT) {
        host_state = event.key_index.index;
      }
    }

    uint64_t current = platform_get_ticks();
    double frame_time = (double)(current - prev) / clock_frequency;
    if (frame_time > MAX_FRAME_TIME) {
      frame_time = MAX_FRAME_TIME;
    }
    prev = current;

    if (STATE_PAUSED(host_state)) {
      accu_cpu = 0;
    }

    /* update accu times */
    if (STATE_ACTIVE(host_state)) {
      accu_cpu = STATE_STEP_ONCE(host_state) ? dt_cpu : (accu_cpu + frame_time);
      accu_timer += STATE_STEP_ONCE(host_state) ? dt_cpu : frame_time;
    }

    /* update physical simulation logic */
    while ((STATE_ACTIVE(host_state)) && accu_cpu >= dt_cpu) {
      int not_cycled = chip8_cycle(&chip8);

      if (not_cycled) {
        fprintf(stderr, "Emulated CPU suffered internal error.\n");
        exit_status = EXIT_FAILURE;
        goto exit_routine;
      }

      /* check breakpoints */
      if (host_state == RUNNING &&
          (is_breakpoint(chip8.pc) ||
           is_breakpoint(chip8.pc + 1))) { /* instruction are of 2B */
        host_state = PAUSED;
        accu_cpu = 0;
        goto cpu_exit;
      }

      accu_cpu -= dt_cpu;
    }
  cpu_exit:;

    while ((STATE_ACTIVE(host_state)) && accu_timer >= dt_timer) {
      // NOTE: since dt and st are unsigned this is false only when both are
      // unset

      if (chip8.dt > 0) {
        chip8.dt--;
      }
      if (chip8.st > 0) {
        chip8.st--;
      }

      accu_timer -= dt_timer;
      if (host_state == STEP_ONCE) {
        break;
      }
    }

    platform_make_beep(platform, STATE_ACTIVE(host_state) && chip8.st > 0);

    if (chip8.draw_flag) {
      int not_rendered = platform_render_frame(platform, chip8.screen,
                                               chip8_config.screen_width,
                                               chip8_config.screen_height);
      if (not_rendered) {
        fprintf(stderr, "Renderer suffered critical error terminating...");
        exit_status = EXIT_FAILURE;
        goto exit_routine;
      }
      chip8.draw_flag = 0;
    }

    if (host_state == STEP_ONCE) {
      host_state = PAUSED;
      accu_cpu = 0;
    }

    /* Sleep the rest of time frame. */
    uint64_t elapsed_ticks = platform_get_ticks() - current;
    double elapsed_sec = (double)elapsed_ticks / clock_frequency;

    if (elapsed_sec < MIN_FRAME_TIME) {
      double gap_ms = (MIN_FRAME_TIME - elapsed_sec) * 1000.0;
      platform_sleep_ms((uint32_t)gap_ms); /* gap drift caught by accumulators*/
    }
  }

exit_routine:
  clear_breakpoint(0x200);
  debug_view_destroy(debugger);
  platform_destroy(platform);

  return exit_status;
}
