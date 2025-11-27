// @Note: These enums are not supposed to comprehensive. Just wrapping what I
// might need for a game or what would be used in the most common cases.

// @Todo:
// [ ] Errors
// [ ] Testing
// [ ] API naming, consistency
// [ ] Later: Implement remaining common functions

enum NET_AddressFamily {
  NET_AddressFamily_Unspecified,
  NET_AddressFamily_IPV4,
  NET_AddressFamily_IPV6,
};

enum NET_SocketType {
  NET_SocketType_Unspecified,
  NET_SocketType_Stream,
  NET_SocketType_Datagram,
  NET_SocketType_Raw,
};

enum NET_Protocol {
  NET_Protocol_Unspecified,
  NET_Protocol_ICMP,
  NET_Protocol_TCP,
  NET_Protocol_UDP,
};

struct NET_IPAddress {
  String8 str;
  U32 v; // Network-order integer representation of ip address
};

// @Todo: Can probably reduce redundancy by just making family part of the IP address.
// It's also kind of weird how we associate a family with IP address, socket address, and
// sockets themselvse.
struct NET_SocketAddress {
  NET_AddressFamily family;
  NET_IPAddress ip_addr;
  U16 port;
};

struct NET_Socket {
  NET_AddressFamily family;
  NET_SocketType type;
  NET_Protocol protocol;
  NET_SocketAddress addr;
  U64 h; // Platform-specific handle
};

static void net_init(void);
static void net_shutdown(void);

static NET_Socket net_socket_open(NET_AddressFamily family, NET_SocketType type, NET_Protocol protocol);
static void net_socket_close(NET_Socket *socket);
static B32 net_socket_bind_addr(NET_Socket *socket, NET_SocketAddress addr);
static void net_socket_set_nonblocking(NET_Socket *socket, B32 toggle);

static void net_send_to(NET_Socket *socket, void *data, U64 size, NET_SocketAddress addr);
static S32 net_receive_from(NET_Socket *socket, void *data, U64 size, NET_SocketAddress *addr);

// Helpers
static NET_IPAddress net_ip_addr(String8 str, NET_AddressFamily family);
static NET_IPAddress net_ip_any(void);
static U16 net_order_u16(U16 v);
