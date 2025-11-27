// @Todo: Might be a good idea to have clients explicitly communicate with server when they disconnect.
enum PacketKind {
  PacketKind_Null,
  PacketKind_Connect,
  PacketKind_Command,
};

struct PacketHeader {
  PacketKind kind;
};
