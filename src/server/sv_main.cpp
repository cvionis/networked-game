#include "base/base_inc.h"
#include "os/os_inc.h"
#include "net/net_inc.h"
#include "protocol/protocol_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "net/net_inc.cpp"
#include "protocol/protocol_inc.cpp"

#define SV_PORT 27015
#define SV_TICK_RATE 10
#define SV_CLIENTS_MAX 8
#define SV_ENTITIES_MAX 8

struct SV_EntityData {
  S32 next;

  V2F32 position;
  V2F32 velocity;
  V2F32 acceleration;
  S32 health;
};

struct SV_Entity {
  S32 idx;
  S32 gen;
};

// @Note: With this approach:
// - iteration over entities must check if the entity slot is empty somehow
// - retrieving an entity should probably check a generation to make sure it wasn't deleted
// - you must perform some basic bounds checking against SV_ENTITIES_MAX
struct SV_World {
  SV_EntityData entities[SV_ENTITIES_MAX + 1]; // item 0: free list, with first item as sentinel.
  S32 entities_count;
};


#if 0
struct Entity {
  V2F32 position;
  S32 health;
};

struct World {
  Entity entities[SV_ENTITIES_MAX];
  S32 entities_count;
};
#endif

#define SV_CMD_BACKUP 256

struct Client {
  NET_SocketAddress addr;
  S32 id; // Just an index into client array used mostly for debugging
  #if 0
  S32 entity;
  #endif
  SV_Entity entity;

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

  #if 0
  World world;
  #endif
  SV_World world;
};

global ServerState server;

static S32
sv_entity_alloc(void)
{
  S32 idx = server.world.entities_count;

  S32 free = server.world.entities[0].next;
  server.world.entities[0].next = server.world.entities[free].next;
  if (free) {
    idx = free;
  }

  return idx;
}

static void
sv_entity_delete(S32 idx)
{
  server.world.entities[idx].next = server.world.entities[0].next;
  server.world.entities[0].next = idx;
}

static SV_Entity
sv_entity_spawn(F32 x, F32 y)
{
  SV_Entity result = {};

  S32 idx = sv_entity_alloc();
  SV_EntityData *ent = &server.world.entities[idx];
  ent->position.x = x;
  ent->position.y = y;
  ent->health = 100;

  server.world.entities_count += 1;
  result.idx = idx;
  result.gen = 0;

  return result;
}

static void
sv_entity_despawn(SV_Entity entity)
{
  S32 idx = entity.idx;
  sv_entity_delete(idx);

  server.world.entities_count -= 1;
  entity.gen += 1;
}

static SV_EntityData *
sv_get_entity_data(SV_Entity entity)
{
  S32 idx = entity.idx;
  SV_EntityData *result = &server.world.entities[idx];
  return result;
}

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
      // Client connect
      if (hdr->kind == PacketKind_Connect) {
        if (!cached_client) {
          Assert(server.clients_count < SV_CLIENTS_MAX);

          Client *cl = &server.clients[server.clients_count];
          cl->addr = addr;
          cl->id = server.clients_count;
          #if 0
          cl->entity = server.world.entities_count;
          #endif

          F32 pos_x = 500.f;
          F32 pos_y = 100.f + 100.f * server.world.entities_count;
          cl->entity = sv_entity_spawn(pos_x, pos_y);

          #if 0
          // Spawn a new entity in the world for the newly-connected client
          Entity *ent = &server.world.entities[server.world.entities_count];
          F32 pos_x = 500.f;
          F32 pos_y = 100.f + 100.f * server.world.entities_count;
          ent->position = v2f32(pos_x, pos_y);
          ent->health = 100;
          #endif

          server.clients_count += 1;
          #if 0
          server.world.entities_count += 1;
          #endif

          printf("[Server] Registered new client with id %d\n", cl->id);
          printf("[Server] Spawned new entity at (%.2f, %.2f)\n", pos_x, pos_y);
        }
      }
      // Client disconnect
      else if (hdr->kind == PacketKind_Disconnect) {
        if (cached_client) {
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
      F32 move_speed = 10.f;

      for (S32 cl_idx = 0; cl_idx < cl_count; cl_idx += 1) {
        Client *cl = &server.clients[cl_idx];
        SV_EntityData *ent_data = sv_get_entity_data(cl->entity);

        while (cl->inputs_read < cl->inputs_write) {
          U8 input_mask = cl->inputs[cl->inputs_read];
          cl->inputs_read += 1;

          B32 key_w = !!(input_mask & (1 << 0));
          B32 key_a = !!(input_mask & (1 << 1));
          B32 key_s = !!(input_mask & (1 << 2));
          B32 key_d = !!(input_mask & (1 << 3));

          ent_data->position.y -= (F32)key_w * move_speed;
          ent_data->position.y += (F32)key_s * move_speed;
          ent_data->position.x -= (F32)key_a * move_speed;
          ent_data->position.x += (F32)key_d * move_speed;
        }
      }

      SV_World snapshot = server.world;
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
