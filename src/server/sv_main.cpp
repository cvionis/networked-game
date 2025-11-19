#include "base/base_inc.h"
#include "os/os_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"

struct ServerState {
  Arena *arena;
  OS_Handle window;
  B32 quit;
};

global ServerState server;

function void
sv_update(void)
{
}

void
entry_point(void)
{
  os_init();

  server.arena = arena_alloc_default();

  while (!server.quit) {
    sv_update();
  }

  arena_release(server.arena);
}
