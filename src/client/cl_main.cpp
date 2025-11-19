#include "base/base_inc.h"
#include "os/os_inc.h"
#include "font/font_inc.h"
#include "render/render_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "font/font_inc.cpp"
#include "render/render_inc.cpp"

struct ClientState {
  Arena *arena;
  OS_Handle window;
  R_Context *renderer;
  R_Font *font;

  B32 quit;
};

global ClientState client;

function void
cl_update(void)
{
  OS_Handle window = client.window;

  OS_EventList *events = os_get_events();
  for (OS_Event *e = events->first; e != 0; e = e->next) {
    if (e->kind == OS_EventKind_WindowClose) {
      client.quit = 1;
    }
  }
}

function void
cl_render(void)
{
  OS_Handle window = client.window;
  R_Context *renderer = client.renderer;

  r_set_clear_color(v4f32(0.128f,0.005f,0.005f,1));
  r_set_viewport(os_window_client_rect(window));
  r_begin_frame(renderer);
  {
    R_Quad quad = {};
    quad.rect = rect_f32(16, 16, 16 + 128, 16 + 128);
    quad.corner_softness = 0.5f;
    quad.radius = 5.f;
    quad.colors[0] =
    quad.colors[1] =
    quad.colors[2] =
    quad.colors[3] = v4f32(1.f,1.f,1.f,1.f);
    r_quad(renderer, &quad, 0);

    r_text(renderer, S8("Hello"), client.font, 32, v2f32(16, 256), v4f32(1.f,1.f,1.f,1.f), 0);
  }
  r_flush(renderer);
  r_end_frame(renderer);
}

void
entry_point(void)
{
  os_init();
  os_gfx_init();
  r_init();

  client.arena = arena_alloc_default();
  client.window = os_window_open(S8("Networking Demo"), 1280, 720);

  r_equip_window(client.window);
  client.renderer = r_context_alloc();
  client.font = r_font_ttf_parse_and_bake(client.arena, S8("../data/fonts/Ithaca.ttf"));

  while (!client.quit) {
    cl_update();
    cl_render();
  }

  r_context_release(client.renderer);
  os_window_close(client.window);
  arena_release(client.arena);
}
