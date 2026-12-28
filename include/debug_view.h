#ifndef DEBUG_VIEW_H
#define DEBUG_VIEW_H 1

#include "chip8.h"
#include "main.h"

typedef struct Chip8Snapshot {
  const Chip8 *chip8;
  HostState chip8_state;
} Chip8Snapshot;

typedef struct DebugView DebugView;
typedef struct DebugViewOps {
  void (*render)(DebugView *self, const Chip8Snapshot *state);
  void (*destroy)(DebugView *self);

} DebugViewOps;

typedef struct DebugView {
  const DebugViewOps *vptr;
} DebugView;

typedef DebugView *(*DebugViewConstructor)(void);

static inline void debug_view_render(DebugView *self,
                                     const Chip8Snapshot *state) {
  self->vptr->render(self, state);
}

static inline void debug_view_destroy(DebugView *self) {
  if (!self)
    return;
  if (!self->vptr->destroy)
    return;

  self->vptr->destroy(self);
}
#endif // !DEBUG_VIEW_H
