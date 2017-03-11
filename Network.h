#pragma once

#define _WINSOCK_DEPRECATED_NO_WARNINGS
#if defined(_WIN32)
#  include <winsock2.h>
#  include <ws2tcpip.h>
#  pragma comment(lib, "ws2_32.lib")
#  define NOTIFY(msg) MessageBox(NULL, TEXT(msg), TEXT("STER Display"), MB_ICONERROR | MB_OK)
#else
#  define NOTIFY(msg) std::cerr << msg << '\n'
#endif
#include <iostream>

class Network
{
  SOCKET sock;
  sockaddr_in addr;
  fd_set fds, readfds;
  timeval timeout;

  // エラーコードの表示
  void showerror()
  {
#ifdef _DEBUG
    switch (WSAGetLastError())
    {
    case WSAEACCES: std::cerr << "WSAEACCES\n"; break;
    case WSAEADDRINUSE: std::cerr << "WSAEADDRINUSE\n"; break;
    case WSAEADDRNOTAVAIL: std::cerr << "WSAEADDRNOTAVAIL\n"; break;
    case WSAEAFNOSUPPORT: std::cerr << "WSAEAFNOSUPPORT\n"; break;
    case WSAECONNABORTED: std::cerr << "WSAECONNABORTED\n"; break;
    case WSAECONNRESET: std::cerr << "WSAECONNRESET\n"; break;
    case WSAEDESTADDRREQ: std::cerr << "WSAEDESTADDRREQ\n"; break;
    case WSAEFAULT: std::cerr << "WSAEFAULT\n"; break;
    case WSAEHOSTUNREACH: std::cerr << "WSAEHOSTUNREACH\n"; break;
    case WSAEINPROGRESS: std::cerr << "WSAEINPROGRESS\n"; break;
    case WSAEINTR: std::cerr << "WSAEINTR\n"; break;
    case WSAEINVAL: std::cerr << "WSAEINVAL\n"; break;
    case WSAEISCONN: std::cerr << "WSAEISCONN\n"; break;
    case WSAEMSGSIZE: std::cerr << "WSAEMSGSIZE\n"; break;
    case WSAENETDOWN: std::cerr << "WSAENETDOWN\n"; break;
    case WSAENETRESET: std::cerr << "WSAENETRESET\n"; break;
    case WSAENETUNREACH: std::cerr << "WSAENETUNREACH\n"; break;
    case WSAENOBUFS: std::cerr << "WSAENOBUFS\n"; break;
    case WSAENOTCONN: std::cerr << "WSAENOTCONN\n"; break;
    case WSAENOTSOCK: std::cerr << "WSAENOTSOCK\n"; break;
    case WSAEOPNOTSUPP: std::cerr << "WSAEOPNOTSUPP\n"; break;
    case WSAESHUTDOWN: std::cerr << "WSAESHUTDOWN\n"; break;
    case WSAETIMEDOUT: std::cerr << "WSAETIMEDOUT\n"; break;
    case WSAEWOULDBLOCK: std::cerr << "WSAEWOULDBLOCK\n"; break;
    case WSANOTINITIALISED: std::cerr << "WSANOTINITIALISED\n"; break;
    default: break;
    }
#endif
  }

public:

  // コンストラクタ
  Network()
    : sock(INVALID_SOCKET)
  {
  }

  // デストラクタ
  ~Network()
  {
    if (sock != INVALID_SOCKET) closesocket(sock);
  }

  // 初期化（アドレスをしていなければサーバ，していればクライアント）
  bool initialize(unsigned short port, const char *address = nullptr)
  {
    // UDP ソケットの作成
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET)
    {
      NOTIFY("ソケットが作成できません。");
      return false;
    }

    // ホストのアドレス
    memset(addr.sin_zero, 0, sizeof addr.sin_zero);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (address)
    {
      hostent *host(gethostbyname(address));
      if (host == nullptr)
      {
        unsigned long remote = inet_addr(address);
        host = gethostbyaddr((char*)&remote, 4, AF_INET);
      }
      if (host == nullptr)
      {
        NOTIFY("サーバーが見つかりません。");
        return false;
      }
      memcpy(&addr.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
    }
    else
    {
      // ソケットにホストのアドレスを関連付ける
      if (bind(sock, reinterpret_cast<sockaddr *>(&addr), static_cast<int>(sizeof addr)) == SOCKET_ERROR)
      {
        showerror();
        NOTIFY("ソケットエラーです。");
        return false;
      }

      // fd_set を初期化する
      FD_ZERO(&readfds);

      // sock からの読み込む
      FD_SET(sock, &readfds);

      // Timeout を 1ms に設定する
      timeout.tv_sec = 10;
      timeout.tv_usec = 0;
    }

    return true;
  }

  // サーバにデータを送信
  int send(const void *buf, int len)
  {
    const int ret(sendto(sock, static_cast<const char *>(buf), len, 0, reinterpret_cast<sockaddr *>(&addr), sizeof addr));
    if (ret == SOCKET_ERROR) showerror();
    return ret;
  }

  // クライアントからデータを受信
  int recv(void *buf, int len)
  {
    // 読み込み用に fd_set を fds に複製する
    memcpy(&fds, &readfds, sizeof fd_set);

    // fds に設定されたソケットへのデータ到着を待つ
    select(0, &fds, NULL, NULL, &timeout);

    // sock にデータが到着したとき
    if (FD_ISSET(sock, &fds))
    {
      // sock からデータを取り出す
      sockaddr_in from;
      int fromlen(static_cast<int>(sizeof from));
      const int ret(recvfrom(sock, static_cast<char *>(buf), len, 0, reinterpret_cast<sockaddr *>(&from), &fromlen));
      if (ret == SOCKET_ERROR) showerror();
      return ret;
    }

    return false;
  }
};
