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
const unsigned int maxSize(65507);

// サーバのタイムアウト (10秒)
const unsigned long timeout(10000UL);

class Network
{
  // ソケット
  SOCKET sock;
  sockaddr_in addr;

public:

  // エラーコードの表示
  int getError() const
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

  // コンストラクタ
  Network()
    : sock(INVALID_SOCKET)
  {
  }

  // コンストラクタ（アドレスを指定していなければサーバ，していればクライアント）
  Network(unsigned short port, const char *address = nullptr)
    : Network()
  {
    initialize(port, address);
  }

  // デストラクタ
  ~Network()
  {
    finalize();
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
    if (address)
    {
      // クライアント側では引数で指定されたアドレスを設定する
      if (inet_pton(AF_INET, address, &addr.sin_addr.s_addr) <= 0)
      {
        const int ret(getError());
        NOTIFY("IP アドレスが不正です。");
        return ret;
      }
    }
    else
    {
      // サーバ側ではすべてのアドレスを受け入れる
      addr.sin_addr.s_addr = INADDR_ANY;

      // ソケットにホストのアドレスを関連付ける
      if (bind(sock, reinterpret_cast<sockaddr *>(&addr), static_cast<int>(sizeof addr)))
      {
        const int ret(getError());
        NOTIFY("BIND に失敗しました。");
        return ret;
      }

      // タイムアウトを設定する
      if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout), sizeof timeout))
      {
        const int ret(getError());
        NOTIFY("TIMEOUT が設定できません。");
        return ret;
      }
    }

    return 0;
  }

  // 終了処理
  void finalize()
  {
    if (running())
    {
      closesocket(sock);
      sock = INVALID_SOCKET;
    }
  }

  // 実行中なら真
  bool running() const
  {
    return sock != INVALID_SOCKET;
  }

  // サーバなら真
  bool isServer() const
  {
    // アドレスが INADDR_ANY ならサーバ
    return addr.sin_addr.s_addr == INADDR_ANY;
  }

  // サーバにデータを送信
  int send(const void *buf, unsigned int len) const
  {
    return sendto(sock, static_cast<const char *>(buf), len,
      0, reinterpret_cast<const sockaddr *>(&addr), sizeof addr);
  }

  // クライアントからデータを受信
  int recv(void *buf, unsigned int len) const
  {
    sockaddr_in from;
    int fromlen(static_cast<int>(sizeof from));
    return recvfrom(sock, static_cast<char *>(buf), len, 0,
      reinterpret_cast<sockaddr *>(&from), &fromlen);
  }

  // パケットのレイアウト
  struct Packet
  {
    // ヘッダのレイアウト
    struct Header
    {
      // シーケンス番号
      unsigned short sequence;

      // 残りのパケット数
      unsigned short count;
    };

    // パケットヘッダ
    Header head;

    // ペイロード
    char data[maxSize - sizeof Packet::head];
  };

  // サーバに 1 フレーム送信
  int sendFrame(const void *buf, unsigned int len) const
  {
    // パケット
    Packet packet;

    // シーケンス番号の初期値は 0
    packet.head.sequence = 0;

    // 残りのパケット数はデータを送りきるのに必要なペイロードの数
    packet.head.count = static_cast<unsigned short>(len - 1) / static_cast<unsigned short>(sizeof packet.data) + 1;

    // 送っていないパケットがある間
    while (packet.head.count > 0)
    {
      // 送信するデータの先頭
      const char *const ptr(static_cast<const char *>(buf) + packet.head.sequence * sizeof packet.data);

      // パケットサイズ
      const unsigned int size(len > sizeof packet.data ? sizeof packet.data : len);

      // ペイロードに 1 パケット分データをコピーする
      memcpy(packet.data, ptr, size);

      // 1 パケット分データを送信する
      const int ret(send(&packet, size + sizeof packet.head));

      // 送信したデータサイズを確かめる
      if (ret < 0)
      {
        // 送信失敗
        getError();
        return ret;
      }

      // 残りのデータ量
      len -= ret - sizeof packet.head;

      // シーケンス番号を進める
      ++packet.head.sequence;

      // 残りのパケット数を減らす
      --packet.head.count;
    }

    return len;
  }

  // クライアントから 1 フレーム受信
  int recvFrame(void *buf, unsigned int len) const
  {
    // パケット
    Packet packet;

    // 受信するパケット数の上限
    const int limit((len - 1) / sizeof packet.data + 1);

    // 受信すべきパケット数
    int total(-1);

    // 受信したパケット数
    int count(0);

    // 最後のパケットを見つけるまで
    do
    {
      // 受信したパケット数をチェック
      if (++count > limit)
      {
        // パケット数が多すぎる
#ifdef _DEBUG
        std::cerr << "too many packets\n";
#endif
        return -1;
      }

      // 1 パケット分データを受信する
      const int ret(recv(&packet, sizeof packet));

      // 受信したデータサイズをチェック
      if (ret < 0)
      {
        // 受信失敗
        getError();
        return ret;
      }

      // ペイロードのサイズ
      const int size(ret - sizeof packet.head);

      // ペイロードのサイズをチェック
      if (size < 0)
      {
        // 短すぎるパケット
#ifdef _DEBUG
        std::cerr << "too short\n";
#endif
        return -1;
      }

      // 保存先の位置
      const unsigned int pos(packet.head.sequence * sizeof packet.data);

      // 保存先に収まるかどうかチェック
      if (pos > len - size)
      {
        // オーバーフロー
#ifdef _DEBUG
        std::cerr << "buffer overflow\n";
#endif
        return -1;
      }

      // 保存先の領域の先頭
      char *const ptr(static_cast<char *>(buf) + pos);

      // ペイロードを保存する
      memcpy(ptr, packet.data, size);

      // 先頭パケットが保持するパケット数を保存する
      if (packet.head.sequence == 0) total = packet.head.count;
    }
    while (packet.head.count > 1);

    // 先頭パケットを受信していないか受信したパケット数が多すぎれば失敗
    if (count > total)
    {
#ifdef _DEBUG
      std::cerr << "broken packet\n";
#endif
      return -1;
    }

    return total - count;
  }
};
