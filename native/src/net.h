// Sockets that never make anybody wait, the same on every system. For collab.cpp, router.h and relay.h.
#pragma once
#include <atomic>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace mg {

#ifdef _WIN32
using Sock = SOCKET;
const Sock NO_SOCK = INVALID_SOCKET;
inline void sock_close(Sock s) { closesocket(s); }
inline bool sock_waits() { const int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAENOTCONN; }
inline bool net_start() { static const bool ok = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }(); return ok; }
inline void sock_free(Sock s) { u_long on = 1; ioctlsocket(s, FIONBIO, &on); }
#else
using Sock = int;
const Sock NO_SOCK = -1;
inline void sock_close(Sock s) { close(s); }
inline bool sock_waits() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR || errno == ENOTCONN; }
inline bool net_start() { return true; }
inline void sock_free(Sock s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif
#ifdef MSG_NOSIGNAL
const int SEND_FLAGS = MSG_NOSIGNAL; // no signal when the other side is gone
#else
const int SEND_FLAGS = 0;
#endif

inline double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

inline void sock_set_up(Sock s) {
    sock_free(s);
    const int on = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&on, sizeof on);
#ifdef SO_NOSIGPIPE
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
}
inline Sock sock_listen(int port, bool local) {
    const Sock q = socket(AF_INET, SOCK_STREAM, 0);
    if (q == NO_SOCK) return q;
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); a.sin_addr.s_addr = htonl(local ? INADDR_LOOPBACK : INADDR_ANY);
    const int on = 1;
#ifdef _WIN32
    setsockopt(q, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&on, sizeof on); // no other program can take the port as well
#else
    setsockopt(q, SOL_SOCKET, SO_REUSEADDR, (const char*)&on, sizeof on);
#endif
    if (bind(q, (const sockaddr*)&a, sizeof a) == 0 && listen(q, 32) == 0) { sock_free(q); return q; }
    sock_close(q);
    return NO_SOCK;
}
inline Sock sock_dial(const sockaddr* at, int size, bool& refused) { // on its way when this returns
    const Sock q = socket(at->sa_family, SOCK_STREAM, 0);
    refused = q == NO_SOCK;
    if (refused) return q;
    sock_set_up(q);
    refused = connect(q, at, (socklen_t)size) != 0 && !sock_waits();
    return q;
}
inline int sock_poll(pollfd* p, size_t n, int ms) {
#ifdef _WIN32
    return WSAPoll(p, (ULONG)n, ms);
#else
    return poll(p, (nfds_t)n, ms);
#endif
}
inline std::string own_address(const char* to = "192.0.2.1") { // the one others in the network reach. Nothing is sent for this
    std::string o = "127.0.0.1";
    const Sock q = socket(AF_INET, SOCK_DGRAM, 0);
    if (q == NO_SOCK) return o;
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons(9);
    inet_pton(AF_INET, to, &a.sin_addr);
    socklen_t n = sizeof a;
    char b[64] = {};
    if (connect(q, (const sockaddr*)&a, sizeof a) == 0 && getsockname(q, (sockaddr*)&a, &n) == 0 && inet_ntop(AF_INET, &a.sin_addr, b, sizeof b)) o = b;
    sock_close(q);
    return o;
}

} // namespace mg
