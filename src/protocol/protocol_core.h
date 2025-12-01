// @Todo: Might be a good idea to have clients explicitly communicate with server when they disconnect.
enum PacketKind {
  PacketKind_Null,
  PacketKind_Connect,
  PacketKind_Disconnect,
  PacketKind_Command,
};

struct PacketHeader {
  PacketKind kind;
};

// @Note: since several main loop frames may pass before
// a single client tick is executed, user commands might
// need to be buffered and sent as a group within a packet.
struct UserCommand {
  PacketHeader hdr;
  // An array of key masks: 0: w | 1: a | 2: s | 3: d
  U8 inputs[4];
  S32 inputs_count;
};

struct Connect {
  PacketHeader hdr;
  char name[32];
};
