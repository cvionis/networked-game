#include "base/base_inc.h"
#include "os/os_inc.h"
#include "font/font_inc.h"
#include "render/render_inc.h"
#include "net/net_inc.h"
#include "protocol/protocol_inc.h"

#include "base/base_inc.cpp"
#include "os/os_inc.cpp"
#include "font/font_inc.cpp"
#include "render/render_inc.cpp"
#include "net/net_inc.cpp"
#include "protocol/protocol_inc.cpp"

#define SV_PORT 27015
#define CL_TICK_RATE 60

// @Note: Just copy and pasting temporarily for testing purposes.
// World snapshots from server should only include what's necessary
// for client to render the world.

struct Entity {
  S32 next;

  V2F32 position;
  V2F32 velocity;
  V2F32 acceleration;
  S32 health;
};

#define CL_ENTITIES_MAX 8
struct World {
  Entity entities[CL_ENTITIES_MAX + 1];
  S32 entities_count;
};

enum Key {
  Key_Null,
  Key_Esc,
  Key_Space,
  Key_Enter,
  Key_Up,
  Key_Left,
  Key_Down,
  Key_Right,
  Key_W,
  Key_A,
  Key_S,
  Key_D,
  Key_Q,
  Key_E,
  Key_R,
  Key_Z,
  Key_0,
  Key_1,
  Key_2,
  Key_3,
  Key_4,
  Key_5,
  Key_6,
  Key_7,
  Key_8,
  Key_9,
  Key_F1,
  Key_F2,
  Key_F3,
  Key_F4,
  Key_F5,
  Key_F6,
  Key_F7,
  Key_F8,
  Key_F9,
  Key_F10,
  Key_F11,
  Key_F12,
  Key_Minus,
  Key_COUNT,
};

enum MouseButton {
  MouseButton_Null,
  MouseButton_Left,
  MouseButton_Middle,
  MouseButton_Right,
  MouseButton_COUNT,
};

struct Input {
  B32 keys[Key_COUNT];
  struct {
    S32 x;
    S32 y;
    B32 buttons[MouseButton_COUNT];
  }mouse;
};

function void
cl_get_input(OS_Handle window, Input *input, OS_EventList *events)
{
  for (OS_Event *e = events->first; e != 0; e = e->next) {
    Key slot = Key_Null;
    MouseButton mouse_slot = MouseButton_Null;

    switch (e->key) {
      case OS_Key_Esc:   { slot = Key_Esc;   }break;
      case OS_Key_Space: { slot = Key_Space; }break;
      case OS_Key_Enter: { slot = Key_Enter; }break;
      case OS_Key_Up:    { slot = Key_Up;    }break;
      case OS_Key_Down:  { slot = Key_Down;  }break;
      case OS_Key_Left:  { slot = Key_Left;  }break;
      case OS_Key_Right: { slot = Key_Right; }break;
      case OS_Key_W:     { slot = Key_W;     }break;
      case OS_Key_A:     { slot = Key_A;     }break;
      case OS_Key_S:     { slot = Key_S;     }break;
      case OS_Key_D:     { slot = Key_D;     }break;
      case OS_Key_Q:     { slot = Key_Q;     }break;
      case OS_Key_E:     { slot = Key_E;     }break;
      case OS_Key_R:     { slot = Key_R;     }break;
      case OS_Key_Z:     { slot = Key_Z;     }break;
      case OS_Key_0:     { slot = Key_0;     }break;
      case OS_Key_1:     { slot = Key_1;     }break;
      case OS_Key_2:     { slot = Key_2;     }break;
      case OS_Key_3:     { slot = Key_3;     }break;
      case OS_Key_4:     { slot = Key_4;     }break;
      case OS_Key_5:     { slot = Key_5;     }break;
      case OS_Key_6:     { slot = Key_6;     }break;
      case OS_Key_7:     { slot = Key_7;     }break;
      case OS_Key_8:     { slot = Key_8;     }break;
      case OS_Key_9:     { slot = Key_9;     }break;
      case OS_Key_F1:    { slot = Key_F1;    }break;
      case OS_Key_F2:    { slot = Key_F2;    }break;
      case OS_Key_F3:    { slot = Key_F3;    }break;
      case OS_Key_F4:    { slot = Key_F4;    }break;
      case OS_Key_F5:    { slot = Key_F5;    }break;
      case OS_Key_F6:    { slot = Key_F6;    }break;
      case OS_Key_F7:    { slot = Key_F7;    }break;
      case OS_Key_F8:    { slot = Key_F8;    }break;
      case OS_Key_F9:    { slot = Key_F9;    }break;
      case OS_Key_F10:   { slot = Key_F10;   }break;
      case OS_Key_F11:   { slot = Key_F11;   }break;
      case OS_Key_F12:   { slot = Key_F12;   }break;
      case OS_Key_Minus: { slot = Key_Minus; }break;

      case OS_Key_MouseLeft:   { mouse_slot = MouseButton_Left;   }break;
      case OS_Key_MouseMiddle: { mouse_slot = MouseButton_Middle; }break;
      case OS_Key_MouseRight:  { mouse_slot = MouseButton_Right;  }break;
    }

    switch (e->kind) {
      case OS_EventKind_KeyPress:   { input->keys[slot] = 1; }break;
      case OS_EventKind_KeyRelease: { input->keys[slot] = 0; }break;

      case OS_EventKind_MousePress:   { input->mouse.buttons[mouse_slot] = 1; }break;
      case OS_EventKind_MouseRelease: { input->mouse.buttons[mouse_slot] = 0; }break;
    }
  }

  V2S32 mouse_pos = os_window_cursor_pos(window);
  input->mouse.x = mouse_pos.x;
  input->mouse.y = mouse_pos.y;
}

function B32
key_pressed(Input *input, Key key)
{
  B32 result = input->keys[key];
  input->keys[key] = 0;
  return result;
}

struct ClientState {
  Arena *arena;
  OS_Handle window;
  R_Context *renderer;
  R_Font *font;
  Input input;

  World world;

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
cl_render(void)
{
  OS_Handle window = client.window;
  R_Context *renderer = client.renderer;

  r_set_clear_color(v4f32(0.128f,0.005f,0.005f,1));
  r_set_viewport(os_window_client_rect(window));
  r_begin_frame(renderer);

  S32 ent_count = client.world.entities_count;
  S32 ent_size = 100;
  for (S32 ent_idx = 0; ent_idx < ent_count; ent_idx += 1) {
    Entity *ent = &client.world.entities[ent_idx];

    R_Quad quad = {};
    quad.rect = rect_f32(
      ent->position.x,
      ent->position.y,
      ent->position.x + ent_size,
      ent->position.y + ent_size
    );

    quad.corner_softness = 1.f;
    quad.radius = 5.f;
    quad.colors[0] =
    quad.colors[1] =
    quad.colors[2] =
    quad.colors[3] = v4f32(1.f,(F32)ent_idx,1.f,1.f);
    r_quad(renderer, &quad, 0);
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

  net_init();

  NET_Socket sock = net_socket_open(
    NET_AddressFamily_IPV4,
    NET_SocketType_Datagram,
    NET_Protocol_UDP
  );

  net_socket_set_nonblocking(&sock, 1);

  NET_SocketAddress server = {};
  server.family = NET_AddressFamily_IPV4;
  server.port = net_order_u16(SV_PORT);
  server.ip_addr = net_ip_addr(S8("127.0.0.1"), NET_AddressFamily_IPV4);

  // Send a one-time "connect" packet to register this client on the server
  {
    PacketHeader hdr = {};
    hdr.kind = PacketKind_Connect;
    net_send_to(&sock, &hdr, sizeof(hdr), server);
  }

  F32 tick_timer = 0;
  F32 seconds_per_tick = 1.f / CL_TICK_RATE;

  // Queue up a a set of inputs to send in the next tick
  UserCommand cmd = {};
  cmd.hdr.kind = PacketKind_Command;

  while (!client.quit) {
    OS_EventList *events = os_get_events();
    for (OS_Event *e = events->first; e != 0; e = e->next) {
      if (e->kind == OS_EventKind_WindowClose) {
        client.quit = 1;
      }
    }

    cl_get_input(client.window, &client.input, events);

    U8 frame_input_mask = 0;
    frame_input_mask |= ((key_pressed(&client.input, Key_W)) << 0);
    frame_input_mask |= ((key_pressed(&client.input, Key_A)) << 1);
    frame_input_mask |= ((key_pressed(&client.input, Key_S)) << 2);
    frame_input_mask |= ((key_pressed(&client.input, Key_D)) << 3);

    if (frame_input_mask) {
      cmd.inputs[cmd.inputs_count] = frame_input_mask;
      cmd.inputs_count = (cmd.inputs_count + 1) % 4;
    }

    F32 delta_time = get_frame_time_seconds();
    tick_timer += delta_time;

    if (tick_timer > seconds_per_tick) {
      tick_timer -= seconds_per_tick;

      // Send the latest set of inputs to the server
      if (cmd.inputs_count > 0) {
        net_send_to(&sock, &cmd, sizeof(cmd), server);
        cmd.inputs_count = 0;
      }

      S32 bytes_received = net_receive_from(&sock, &client.world, sizeof(client.world), &server);
      if (bytes_received > 0) {
        printf("%s", "[Client] Received snapshot from server\n");
      }
    }

    cl_render();
  }

  // Send a 'disconnect' packet to the server so it knows to unregister this client
  {
    PacketHeader hdr = {};
    hdr.kind = PacketKind_Disconnect;
    net_send_to(&sock, &hdr, sizeof(hdr), server);
  }

  net_socket_close(&sock);
  net_shutdown();

  r_context_release(client.renderer);
  os_window_close(client.window);
  arena_release(client.arena);
}
