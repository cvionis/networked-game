#include "base/base_inc.h"
#include "os/os_inc.h"
#include "net/net_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "net/net_inc.cpp"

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

  net_init();

  NET_Socket sock = net_socket_open(
    NET_AddressFamily_IPV4,
    NET_SocketType_Datagram,
    NET_Protocol_UDP
  );

  NET_SocketAddress addr = {};
  addr.family = NET_AddressFamily_IPV4;
  addr.port = net_order_u16(SV_PORT);
  addr.ip_addr = net_ip_any();

  net_socket_bind_addr(&sock, &addr);
  net_socket_set_nonblocking(&sock, 1);

  printf("Listening on port %d\n", SV_PORT);

  NET_SocketAddress client_addr = {};
  B32 client_known = 0;

  F32 tick_timer = 0;
  F32 seconds_per_tick = 1.f / SV_TICK_RATE;

  while (!server.quit) {
    U8 buff[1024];

    NET_SocketAddress from;
    S32 bytes_received = net_receive_from(&sock, buff, sizeof(buff), &from);
    if (bytes_received > 0) {
      buff[bytes_received] = 0;
      printf("[Server] Received: \"%s\"\n", buff);

      client_addr = from;
      client_known = 1;

      F32 delta_time = get_frame_time_seconds();
      tick_timer += delta_time;

      if (tick_timer > seconds_per_tick) {
        tick_timer -= seconds_per_tick;

        if (client_known) {
          U8 snapshot[] = "Snapshot from the server!";
          net_send_to(&sock, snapshot, sizeof(snapshot), &client_addr);
        }
      }
    }
  }

  arena_release(server.arena);
}
