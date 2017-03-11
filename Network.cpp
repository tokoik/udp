#include "Network.h"
#if defined(_WIN32)
#  pragma comment(lib, "ws2_32.lib")
#endif
#include <cstdio>

void Network::showerror()
{
  switch (WSAGetLastError())
  {
  case WSAEACCES: printf("WSAEACCES\n"); break;
  case WSAEADDRINUSE: printf("WSAEADDRINUSE\n"); break;
  case WSAEADDRNOTAVAIL: printf("WSAEADDRNOTAVAIL\n"); break;
  case WSAEAFNOSUPPORT: printf("WSAEAFNOSUPPORT\n"); break;
  case WSAECONNABORTED: printf("WSAECONNABORTED\n"); break;
  case WSAECONNRESET: printf("WSAECONNRESET\n"); break;
  case WSAEDESTADDRREQ: printf("WSAEDESTADDRREQ\n"); break;
  case WSAEFAULT: printf("WSAEFAULT\n"); break;
  case WSAEHOSTUNREACH: printf("WSAEHOSTUNREACH\n"); break;
  case WSAEINPROGRESS: printf("WSAEINPROGRESS\n"); break;
  case WSAEINTR: printf("WSAEINTR\n"); break;
  case WSAEINVAL: printf("WSAEINVAL\n"); break;
  case WSAEISCONN: printf("WSAEISCONN\n"); break;
  case WSAEMSGSIZE: printf("WSAEMSGSIZE\n"); break;
  case WSAENETDOWN: printf("WSAENETDOWN\n"); break;
  case WSAENETRESET: printf("WSAENETRESET\n"); break;
  case WSAENETUNREACH: printf("WSAENETUNREACH\n"); break;
  case WSAENOBUFS: printf("WSAENOBUFS\n"); break;
  case WSAENOTCONN: printf("WSAENOTCONN\n"); break;
  case WSAENOTSOCK: printf("WSAENOTSOCK\n"); break;
  case WSAEOPNOTSUPP: printf("WSAEOPNOTSUPP\n"); break;
  case WSAESHUTDOWN: printf("WSAESHUTDOWN\n"); break;
  case WSAETIMEDOUT: printf("WSAETIMEDOUT\n"); break;
  case WSAEWOULDBLOCK: printf("WSAEWOULDBLOCK\n"); break;
  case WSANOTINITIALISED: printf("WSANOTINITIALISED\n"); break;
  default: printf("UNKNOWN\n"); break;
  }
}
