// @Note: These enums are not supposed to comprehensive. Just wrapping what I
// might need for a game or what would be used in the most common cases.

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

// @Note: Don't differentiate between sockaddr and sockaddr_in.

struct NET_SocketAddress {
  NET_AddressFamily family;
  NET_IPAddress ip_addr;
  U64 port;
};

struct NET_Socket {
  NET_AddressFamily family;
  NET_SocketType type;
  NET_Protocol protocol;
  NET_SocketAddress addr;
  U64 h;
};

static void net_init(void);
static void net_shutdown(void);

static NET_Socket net_socket_create(NET_AddressFamily family, NET_SocketType type, NET_Protocol protocol);
static void net_socket_bind_address(NET_Socket *socket, NET_SocketAddress addr);
static void net_socket_close(NET_Socket *socket);
static void net_socket_set_nonblocking(NET_Socket *socket, B32 toggle);

static void net_send_to(void);
static void net_send(void);
static void net_receive_from(void);
static void net_receive(void);

// Helpers
static NET_IPAddress net_make_ip_addr(String8 str);
