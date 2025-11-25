#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#pragma comment(lib, "Ws2_32.lib")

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
net_socket_create(NET_AddressFamily family, NET_SocketType type, NET_Protocol protocol)
{
  NET_Socket result = {};

  U64 win32_family = net_win32_address_family(family);
  U64 win32_type = net_win32_socket_type(type);
  U64 win32_protocol = net_win32_protocol(protocol);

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
net_socket_set_nonblocking(NET_Socket *socket, B32 toggle)
{
  U64 h = socket->h;
  ioctlsocket(h, FIONBIO, (u_long *)&toggle);
}

/*

// @Resume: Example of desired usage code

NET_SocketAddress addr = {
  .family = NET_AddressFamily_IPV4,
  .ip_addr = net_ip_addr("127.0.0.1"),
  .port = net_order(666),
};
net_socket_bind_address(&socket, addr);
 */

static void
net_socket_bind_address(NET_Socket *socket, NET_SocketAddress addr)
{

}
