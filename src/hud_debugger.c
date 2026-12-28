#include "../include/hud_debugger.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct Debugger {
  DebugView view_interface;
} Debugger;

static void render(DebugView *self, const Chip8Snapshot *state);
static void destroy(DebugView *self);

static const DebugViewOps DEBUG_VIEW_OPS = {.render = render,
                                            .destroy = destroy};

DebugView *hud_debugger_constructor(void) {
  Debugger *deb = malloc(sizeof(Debugger));

  if (!deb) {
    // NOTE: handle me
    return NULL;
  }

  deb->view_interface.vptr = &DEBUG_VIEW_OPS;

  return &(deb->view_interface);
}

static void render(DebugView *self, const Chip8Snapshot *state) {
  // TODO: write hud logic with CSI
  Debugger *deb = (Debugger *)self;
}

static void destroy(DebugView *self) {
  if (!self)
    return;
  Debugger *object = (Debugger *)self;

  free(object);
  object = NULL;
}
