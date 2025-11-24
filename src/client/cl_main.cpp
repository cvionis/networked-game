#include "base/base_inc.h"
#include "os/os_inc.h"
#include "font/font_inc.h"
#include "render/render_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "font/font_inc.cpp"
#include "render/render_inc.cpp"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#pragma comment(lib, "Ws2_32.lib")

#define SV_PORT 27015
#define CL_TICK_RATE 120

struct ClientState {
  Arena *arena;
  OS_Handle window;
  R_Context *renderer;
  R_Font *font;

  B32 quit;
};

global ClientState client;

function F32
get_frame_time_seconds(void)
{
  static F64 prev_ticks = 0;
  F64 curr_ticks = os_get_ticks();
  F32 delta_time = (F32)(curr_ticks - prev_ticks) / (F32)os_get_ticks_frequency();
  prev_ticks = curr_ticks;
  return delta_time;
}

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

  WSAData wsa;
  WSAStartup(MAKEWORD(2,2), &wsa);

  SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  // Set to non-blocking
  U64 mode = 1;
  ioctlsocket(sock, FIONBIO, (u_long *)&mode);

  struct sockaddr_in server = {};
  server.sin_family = AF_INET;
  server.sin_port = htons(SV_PORT);
  inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

  F32 tick_timer = 0;
  F32 seconds_per_tick = 1.f / CL_TICK_RATE;

  while (!client.quit) {
    F32 delta_time = get_frame_time_seconds();
    tick_timer += delta_time;

    if (tick_timer > seconds_per_tick) {
      tick_timer -= seconds_per_tick;

      char data[] = "Hello from the client!";
      sendto(sock, data, sizeof(data), 0, (const sockaddr *)&server, sizeof(server));

      char buff[1024];
      struct sockaddr_in from;
      U64 from_size = sizeof(from);

      U64 bytes_received = recvfrom(sock, buff, sizeof(buff), 0, (sockaddr *)&server, (int *)&from_size);
      if ((bytes_received != SOCKET_ERROR) && (bytes_received > 0)) {
        buff[bytes_received] = 0;
        printf("[Client] Received: \"%s\"\n", buff);
      }
    }
    cl_render();
  }

  closesocket(sock);
  WSACleanup();

  r_context_release(client.renderer);
  os_window_close(client.window);
  arena_release(client.arena);
}
