#include "base/base_inc.h"
#include "os/os_inc.h"
#include "net/net_inc.h"
#include "protocol/protocol_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "net/net_inc.cpp"
#include "protocol/protocol_inc.cpp"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#pragma comment(lib, "Ws2_32.lib")

#define SV_PORT 27015
#define SV_TICK_RATE 50
#define SV_CLIENTS_MAX 8
#define SV_ENTITIES_MAX 8

struct Entity {
  V2F32 position;
  S32 health;
};

struct World {
  Entity entities[SV_ENTITIES_MAX];
  S32 entities_count;
};

struct Client {
  NET_SocketAddress addr;
  S32 id;     // Just an index into client array used mostly for debugging
  S32 entity; // Index into entity array
};

struct ServerState {
  Arena *arena;
  OS_Handle window;
  B32 quit;

  Client clients[SV_CLIENTS_MAX];
  S32 clients_count;

  World world;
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

static B32
socket_addr_cmp(NET_SocketAddress a, NET_SocketAddress b)
{
  B32 port_eq = (a.port == b.port);
  B32 ip_eq = (a.ip_addr.v == b.ip_addr.v);
  return (port_eq && ip_eq);
}

void
entry_point(void)
{
  os_init();
  net_init();

  server.arena = arena_alloc_default();

  NET_Socket sock = net_socket_open(
    NET_AddressFamily_IPV4,
    NET_SocketType_Datagram,
    NET_Protocol_UDP
  );

  NET_SocketAddress addr = {};
  addr.family = NET_AddressFamily_IPV4;
  addr.port = net_order_u16(SV_PORT);
  addr.ip_addr = net_ip_any();

  net_socket_bind_addr(&sock, addr);
  net_socket_set_nonblocking(&sock, 1);

  printf("Listening on port %d\n", SV_PORT);

  F32 tick_timer = 0;
  F32 seconds_per_tick = 1.f / SV_TICK_RATE;

  while (!server.quit) {
    NET_SocketAddress addr = {};
    PacketHeader data = {};

    while (net_receive_from(&sock, &data, sizeof(data), &addr)) {
      Client *cached_client = 0;

      // Determine if the client we received this packet from is currently cached
      for (S32 cl_idx = 0; cl_idx < SV_CLIENTS_MAX; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        if (socket_addr_cmp(addr, cl->addr)) {
          cached_client = cl;
          break;
        }
      }

      // 'Connect' packets
      if (data.kind == PacketKind_Connect) {
        if (!cached_client) {
          Assert(server.clients_count < SV_CLIENTS_MAX);

          Client *cl = &server.clients[server.clients_count];
          cl->addr = addr;
          cl->id = server.clients_count;
          cl->entity = server.world.entities_count;

          // Spawn a new entitiy in the world for the new client
          Entity *ent = &server.world.entities[server.world.entities_count];
          F32 pos_x = 500.f;
          F32 pos_y = 500.f + 100.f * server.world.entities_count;
          ent->position = v2f32(pos_x, pos_y);
          ent->health = 100;

          server.clients_count += 1;
          server.world.entities_count += 1;

          printf("[Server] Registered new client with id %d\n", cl->id);
        }
      }
      // 'Command' packets
      else if (data.kind == PacketKind_Command) {
        if (cached_client) {
          printf("[Server] Received command from client %d\n", cached_client->id);
        }
      }
    }

    // Simulate the world
    F32 delta_time = get_frame_time_seconds();
    tick_timer += delta_time;

    if (tick_timer > seconds_per_tick) {
      tick_timer -= seconds_per_tick;

      S32 ent_count = server.world.entities_count;
      for (S32 ent_idx = 0; ent_idx < ent_count; ent_idx += 1) {
        Entity *ent = &server.world.entities[ent_idx];
        ent->position.x += delta_time * 0.1f;
      }

      S32 cl_count = server.clients_count;
      World snapshot = server.world;
      for (S32 cl_idx = 0; cl_idx < cl_count; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        net_send_to(&sock, &snapshot, sizeof(snapshot), cl->addr);
      }
    }

    #if 0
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
          net_send_to(&sock, snapshot, sizeof(snapshot), client_addr);
        }
      }
    }
    #endif

  }

  arena_release(server.arena);
}
