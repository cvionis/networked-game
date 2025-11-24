#include "base/base_inc.h"
#include "os/os_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#pragma comment(lib, "Ws2_32.lib")

#define SV_PORT 27015
#define SV_TICK_RATE 50

struct ServerState {
  Arena *arena;
  OS_Handle window;
  B32 quit;
};

global ServerState server;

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
sv_update(void)
{
}

void
entry_point(void)
{
  os_init();

  server.arena = arena_alloc_default();

  WSADATA wsa;
  WSAStartup(MAKEWORD(2,2), &wsa);

  SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(SV_PORT);
  addr.sin_addr.s_addr = INADDR_ANY;
  bind(sock, (const sockaddr *)&addr, sizeof(addr));

  // Set to non-blocking
  U64 mode = 1;
  ioctlsocket(sock, FIONBIO, (u_long *)&mode);

  printf("Listening on port %d\n", SV_PORT);

  struct sockaddr_in client_addr;
  B32 client_known = 0;

  F32 tick_timer = 0;
  F32 seconds_per_tick = 1.f / SV_TICK_RATE;

  while (!server.quit) {
    char buff[1024];

    struct sockaddr_in from;
    U64 from_size = sizeof(from);

    U64 bytes_received = recvfrom(sock, buff, sizeof(buff), 0, (sockaddr *)&from, (int *)&from_size);
    if (bytes_received != SOCKET_ERROR) {
      if (bytes_received > 0) {
        buff[bytes_received] = 0;
        printf("[Server] Received: \"%s\"\n", buff);
      }

      client_addr = from;
      client_known = 1;

      F32 delta_time = get_frame_time_seconds();
      tick_timer += delta_time;

      if (tick_timer > seconds_per_tick) {
        tick_timer -= seconds_per_tick;

        if (client_known) {
          char snapshot[] = "Snapshot from the server!";
          sendto(sock, snapshot, sizeof(snapshot), 0, (const sockaddr *)&client_addr, sizeof(client_addr));
        }
      }
    }
  }

  arena_release(server.arena);
}
