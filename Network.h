#pragma once

#if defined(_WIN32)
#  define NOTIFY(msg) MessageBox(NULL, TEXT(msg), TEXT("STER Display"), MB_ICONERROR | MB_OK)
#  include <winsock2.h>
#  include <ws2tcpip.h>
#  pragma comment(lib, "ws2_32.lib")
#else
#  define NOTIFY(msg) std::cerr << msg << '\n'
#endif
#include <iostream>

// 最大データサイズ
const int maxSize(65507);

class Network
{
  SOCKET sock;
  sockaddr_in addr;
  timeval timeout;

  // エラーコードの表示
  int getError()
  {
    const int err(WSAGetLastError());

#ifdef _DEBUG
    switch (err)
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
    case WSAEINVALIDPROCTABLE: std::cerr << "WSAEINVALIDPROCTABLE\n"; break;
    case WSAEINVALIDPROVIDER: std::cerr << "WSAEINVALIDPROVIDER\n"; break;
    case WSAEISCONN: std::cerr << "WSAEISCONN\n"; break;
    case WSAEMFILE: std::cerr << "WSAEMFILE\n"; break;
    case WSAEMSGSIZE: std::cerr << "WSAEMSGSIZE\n"; break;
    case WSAENETDOWN: std::cerr << "WSAENETDOWN\n"; break;
    case WSAENETRESET: std::cerr << "WSAENETRESET\n"; break;
    case WSAENETUNREACH: std::cerr << "WSAENETUNREACH\n"; break;
    case WSAENOBUFS: std::cerr << "WSAENOBUFS\n"; break;
    case WSAENOTCONN: std::cerr << "WSAENOTCONN\n"; break;
    case WSAENOTSOCK: std::cerr << "WSAENOTSOCK\n"; break;
    case WSAEOPNOTSUPP: std::cerr << "WSAEOPNOTSUPP\n"; break;
    case WSAEPROTONOSUPPORT: std::cerr << "WSAEPROTONOSUPPORT\n"; break;
    case WSAEPROTOTYPE: std::cerr << "WSAEPROTOTYPE\n"; break;
    case WSAEPROVIDERFAILEDINIT: std::cerr << "WSAEPROVIDERFAILEDINIT\n"; break;
    case WSAESHUTDOWN: std::cerr << "WSAESHUTDOWN\n"; break;
    case WSAESOCKTNOSUPPORT: std::cerr << "WSAESOCKTNOSUPPORT\n"; break;
    case WSAETIMEDOUT: std::cerr << "WSAETIMEDOUT\n"; break;
    case WSAEWOULDBLOCK: std::cerr << "WSAEWOULDBLOCK\n"; break;
    case WSANOTINITIALISED: std::cerr << "WSANOTINITIALISED\n"; break;
    default: break;
    }
#endif

    return err;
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

  // 初期化（アドレスを指定していなければサーバ，していればクライアント）
  int initialize(unsigned short port, const char *address = nullptr)
  {
    // UDP ソケットの作成
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET)
    {
      const int ret(getError());
      NOTIFY("ソケットが作成できません。");
      return ret;
    }

    // ホストのアドレス
    memset(addr.sin_zero, 0, sizeof addr.sin_zero);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (address)
    {
      if (inet_pton(AF_INET, address, &addr.sin_addr.s_addr) <= 0)
      {
        const int ret(getError());
        NOTIFY("IP アドレスが不正です。");
        return ret;
      }
    }
    else
    {
      // ソケットにホストのアドレスを関連付ける
      if (bind(sock, reinterpret_cast<sockaddr *>(&addr), static_cast<int>(sizeof addr)))
      {
        const int ret(getError());
        NOTIFY("BIND に失敗しました。");
        return ret;
      }

      // Timeout を 10 秒に設定する
      const unsigned long timeout(10000);
      if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof timeout))
      {
        const int ret(getError());
        NOTIFY("TIMEOUT が設定できません。");
        return ret;
      }
    }

    return 0;
  }

  // サーバにデータを送信
  int send(const void *buf, int len)
  {
    for (const char *ptr(static_cast<const char *>(buf)); len > 0;)
    {
      const int size(len > maxSize ? maxSize : len);
      const int ret(sendto(sock, ptr, size, 0, reinterpret_cast<sockaddr *>(&addr), sizeof addr));
      if (ret == SOCKET_ERROR)
      {
        getError();
        return ret;
      }
      ptr += ret;
      len -= ret;
    }

    return len;
  }

  // クライアントからデータを受信
  int recv(void *buf, int len)
  {
    for (char *ptr(static_cast<char *>(buf)); len > 0;)
    {
      // sock からデータを取り出す
      sockaddr_in from;
      int fromlen(static_cast<int>(sizeof from));
      const int ret(recvfrom(sock, ptr, len, 0, reinterpret_cast<sockaddr *>(&from), &fromlen));
      if (ret == SOCKET_ERROR)
      {
        getError();
        return ret;
      }
      ptr += ret;
      len -= ret;
    }

    return len;
  }
};
