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
#define SV_TICK_RATE 10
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

#define SV_CMD_BACKUP 256

struct Client {
  NET_SocketAddress addr;
  S32 id;     // Just an index into client array used mostly for debugging
  S32 entity; // Index into entity array

  // Ring buffer for queued user commands
  U8 inputs[SV_CMD_BACKUP];
  S32 inputs_write;
  S32 inputs_read;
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

function void
os_sleep(S32 ms)
{
  Sleep(ms);
}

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
    F32 delta_time = get_frame_time_seconds();
    tick_timer += delta_time;

    NET_SocketAddress addr = {};
    U8 recv[1024] = {};
    while (net_receive_from(&sock, &recv, sizeof(recv), &addr)) {
      Client *cached_client = 0;

      // Determine if the client we received this packet from is currently cached
      for (S32 cl_idx = 0; cl_idx < SV_CLIENTS_MAX; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        if (socket_addr_cmp(addr, cl->addr)) {
          cached_client = cl;
          break;
        }
      }

      PacketHeader *hdr = (PacketHeader *)recv;
      // New client connection
      if (hdr->kind == PacketKind_Connect) {
        if (!cached_client) {
          Assert(server.clients_count < SV_CLIENTS_MAX);

          Client *cl = &server.clients[server.clients_count];
          cl->addr = addr;
          cl->id = server.clients_count;
          cl->entity = server.world.entities_count;

          // Spawn a new entitiy in the world for the newly-connected client
          Entity *ent = &server.world.entities[server.world.entities_count];
          F32 pos_x = 500.f;
          F32 pos_y = 100.f + 100.f * server.world.entities_count;
          ent->position = v2f32(pos_x, pos_y);
          ent->health = 100;

          server.clients_count += 1;
          server.world.entities_count += 1;

          printf("[Server] Registered new client with id %d\n", cl->id);
        }
      }
      // User command
      else if (hdr->kind == PacketKind_Command) {
        if (cached_client) {
          Client *cl = cached_client;
          UserCommand *cmd = (UserCommand *)recv;

          U8 *inputs = cmd->inputs;
          S32 inputs_count = cmd->inputs_count;
          for (S32 input_idx = 0; input_idx < inputs_count; input_idx += 1) {
            cl->inputs[cl->inputs_write] = inputs[input_idx];
            cl->inputs_write = (cl->inputs_write + 1) % SV_CMD_BACKUP;
          }

          printf("[Server] Received command from client %d\n", cached_client->id);
        }
      }
    }

    if (tick_timer > seconds_per_tick) {
      tick_timer -= seconds_per_tick;

      S32 cl_count = server.clients_count;
      F32 move_speed = 6.f;

      for (S32 cl_idx = 0; cl_idx < cl_count; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        Entity *ent = &server.world.entities[cl->entity];

        while (cl->inputs_read < cl->inputs_write) {
          U8 input_mask = cl->inputs[cl->inputs_read];
          cl->inputs_read += 1;

          B32 key_w = !!(input_mask & (1 << 0));
          B32 key_a = !!(input_mask & (1 << 1));
          B32 key_s = !!(input_mask & (1 << 2));
          B32 key_d = !!(input_mask & (1 << 3));

          ent->position.y -= (F32)key_w * move_speed;
          ent->position.y += (F32)key_s * move_speed;
          ent->position.x += (F32)key_d * move_speed;
          ent->position.x -= (F32)key_a * move_speed;
        }
      }

      #if 0
      S32 ent_count = server.world.entities_count;
      for (S32 ent_idx = 0; ent_idx < ent_count; ent_idx += 1) {
        Entity *ent = &server.world.entities[ent_idx];
        if (ent->health > 0) {
          ent->position.x += 6.f * delta_time + 0.5f*ent_idx;
        }
      }
      #endif

      World snapshot = server.world;
      for (S32 cl_idx = 0; cl_idx < cl_count; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        S32 bytes_sent = net_send_to(&sock, &snapshot, sizeof(snapshot), cl->addr);
        printf("Bytes sent to client %d: %d\n", cl_idx, bytes_sent);
      }
    }

    os_sleep(1);
  }

  arena_release(server.arena);
}
