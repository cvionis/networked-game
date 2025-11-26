#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#pragma comment(lib, "Ws2_32.lib")

// Internal Win32 helpers

static ADDRESS_FAMILY
net_win32_address_family(NET_AddressFamily family)
{
  ADDRESS_FAMILY result = 0;

  switch (family) {
    case NET_AddressFamily_IPV4: { result = AF_INET;  }break;
    case NET_AddressFamily_IPV6: { result = AF_INET6; }break;
  }

  return result;
}

static U32
net_win32_socket_type(NET_SocketType type)
{
  U32 result = 0;

  switch (type) {
    case NET_SocketType_Stream:   { result = SOCK_STREAM; }break;
    case NET_SocketType_Datagram: { result = SOCK_DGRAM;  }break;
    case NET_SocketType_Raw:      { result = SOCK_RAW;    }break;
  }

  return result;
}

static U32
net_win32_protocol(NET_Protocol protocol)
{
  U32 result = 0;

  switch (protocol) {
    case NET_Protocol_ICMP: { result = IPPROTO_ICMP; }break;
    case NET_Protocol_TCP:  { result = IPPROTO_TCP;  }break;
    case NET_Protocol_UDP:  { result = IPPROTO_UDP;  }break;
  }

  return result;
}

static in_addr
net_win32_in_addr(NET_IPAddress addr)
{
  in_addr result = {};
  result.s_addr = addr.v;
  return result;
}

// @Note: Shouldn't ever use this directly, as it doesn't contain
// all the information our socket addresses need. sockaddr is used
// as a generic interface, which sockaddr_in implements.
#if 0
static sockaddr
net_win32_sockaddr(NET_SocketAddress *addr)
{
  sockaddr result = {};
  result.sa_family = net_win32_address_family(addr->family);
  return result;
}
#endif

static sockaddr_in
net_win32_sockaddr_in(NET_SocketAddress *addr)
{
  sockaddr_in result = {};
  result.sin_family = net_win32_address_family(addr->family);
  result.sin_port = addr->port;
  result.sin_addr = net_win32_in_addr(addr->ip_addr);
  return result;
}

// Helper functions

static NET_IPAddress
net_ip_addr(String8 str, NET_AddressFamily family)
{
  NET_IPAddress result = {};
  U32 win32_family = net_win32_address_family(family);

  result.str = str;
  inet_pton(win32_family, (PCSTR)str.data, &result.v);
  return result;
}

static U16
net_order_u16(U16 v)
{
  U16 result = htons(v);
  return result;
}

// Networking API

static void
net_init(void)
{
  WSAData wsa;
  WSAStartup(MAKEWORD(2,2), &wsa);
}

static void
net_shutdown(void)
{
  WSACleanup();
}

static NET_Socket
net_socket_open(NET_AddressFamily family, NET_SocketType type, NET_Protocol protocol)
{
  NET_Socket result = {};

  U32 win32_family = net_win32_address_family(family);
  U32 win32_type = net_win32_socket_type(type);
  U32 win32_protocol = net_win32_protocol(protocol);

  U64 h = (U64)socket(win32_family, win32_type, win32_protocol);
  if (h != INVALID_SOCKET) {
    result.h = h;
    result.family = family;
    result.type = type;
    result.protocol = protocol;
  }

  return result;
}

static void
net_socket_close(NET_Socket *socket)
{
  U64 h = socket->h;
  closesocket(h);
  MemoryZeroStruct(socket);
}

static void
net_socket_set_nonblocking(NET_Socket *socket, B32 toggle)
{
  U64 h = socket->h;
  ioctlsocket(h, FIONBIO, (u_long *)&toggle);
}

/*

Example:

NET_SocketAddress addr = {
  .family = NET_AddressFamily_IPV4,
  .ip_addr = net_ip_addr("127.0.0.1"),
  .port = net_order(666),
};
net_socket_bind_addr(&socket, addr);
 */

static B32
net_socket_bind_addr(NET_Socket *socket, NET_SocketAddress addr)
{
  U64 h = socket->h;
  sockaddr_in win32_addr = net_win32_sockaddr_in(&addr);
  U32 win32_addr_size = sizeof(win32_addr);

  B32 result = bind(h, (const sockaddr *)&win32_addr, win32_addr_size);
  return result;
}

static void
net_send_to(NET_Socket *socket, U8 *data, U64 size, NET_SocketAddress *dst)
{
  U64 h = socket->h;
  sockaddr_in win32_dst = net_win32_sockaddr_in(dst);
  S32 res = sendto(h, (const char *)data, (int)size, 0, (const sockaddr *)&win32_dst, sizeof(win32_dst));
  int err = WSAGetLastError();
  (void)err;
}

static S32
net_receive_from(NET_Socket *socket, U8 *data, U64 size, NET_SocketAddress *src)
{
  S32 bytes_received = 0;

  U64 h = socket->h;
  sockaddr_in win32_src = net_win32_sockaddr_in(src);
  U64 recv_size = sizeof(win32_src);

  S32 res = recvfrom(h, (char *)data, (int)size, 0, (sockaddr *)&win32_src, (int *)&recv_size);
  if ((res != SOCKET_ERROR) && (res > 0)) {
    bytes_received = res;
  }
  return bytes_received;
}
