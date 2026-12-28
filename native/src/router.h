// Lets the host be reached from everywhere: asks the router (UPnP) for a port and for the address it has in the internet. No other computer is asked.
// Everything here waits, so it runs in a thread of its own. What a router answers is not trusted: only the device that answered is spoken to.
#pragma once
#include "net.h"
#include <algorithm>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace mg {

struct Door {
    std::atomic<int> state{0}; // 0 asking, 1 open, 2 not possible
    std::atomic<bool> stop{false}, done{false};
    std::string address, why; // set before state, never after it
    int port = 0;
};

namespace router {

inline std::string between(const std::string& s, const std::string& a, const std::string& b) {
    const size_t i = s.find(a), j = i == s.npos ? i : s.find(b, i + a.size());
    if (j == s.npos) return "";
    std::string o = s.substr(i + a.size(), j - i - a.size());
    while (!o.empty() && isspace((unsigned char)o.back())) o.pop_back();
    while (!o.empty() && isspace((unsigned char)o.front())) o.erase(0, 1);
    return o;
}
inline std::string small(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }
struct Url { std::string host, path; int port = 80; };
inline bool url_read(const std::string& s, Url& u) { // http://1.2.3.4:5000/path, nothing else
    if (small(s.substr(0, 7)) != "http://") return false;
    const size_t slash = s.find('/', 7), end = slash == s.npos ? s.size() : slash;
    const std::string h = s.substr(7, end - 7);
    const size_t colon = h.find(':');
    u.path = slash == s.npos ? "/" : s.substr(slash);
    u.port = colon == h.npos ? 80 : atoi(h.c_str() + colon + 1);
    u.host = h.substr(0, colon);
    for (char c : u.path) if ((unsigned char)c <= 32) return false;
    in_addr a;
    return u.port > 0 && u.port < 65536 && inet_pton(AF_INET, u.host.c_str(), &a) == 1;
}
inline bool public_address(const std::string& s) {
    in_addr a;
    if (inet_pton(AF_INET, s.c_str(), &a) != 1) return false;
    const unsigned v = ntohl(a.s_addr), x = v >> 24, y = v >> 16 & 255;
    return !(x == 0 || x == 10 || x == 127 || x >= 224 || (x == 172 && y >= 16 && y < 32) || (x == 192 && y == 168) || (x == 169 && y == 254) || (x == 100 && y >= 64 && y < 128)); // the last: a provider that shares one address among many
}
inline bool wait_for(Sock s, short what, double until) {
    pollfd p{};
    p.fd = s; p.events = what;
    const int ms = (int)((until - now()) * 1000);
    return ms > 0 && sock_poll(&p, 1, ms) > 0;
}
inline int ask(const Url& u, const char* verb, const std::string& headers, const std::string& body, std::string& answer) { // the status, 0 = none
    answer.clear();
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons((unsigned short)u.port);
    inet_pton(AF_INET, u.host.c_str(), &a.sin_addr);
    bool refused = false;
    const Sock s = sock_dial((const sockaddr*)&a, sizeof a, refused);
    if (s == NO_SOCK) return 0;
    const double until = now() + 5;
    std::string o = std::string(verb) + " " + u.path + " HTTP/1.1\r\nHost: " + u.host + ":" + std::to_string(u.port) + "\r\nConnection: close\r\n" + headers;
    if (!body.empty()) o += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    o += "\r\n" + body;
    bool ok = !refused;
    while (ok && !o.empty()) {
        ok = wait_for(s, POLLOUT, until);
        const int n = ok ? (int)::send(s, o.data(), (int)o.size(), SEND_FLAGS) : 0;
        if (n > 0) o.erase(0, (size_t)n);
        else if (!sock_waits()) ok = false;
    }
    std::string in;
    size_t start = in.npos, length = in.npos;
    char b[8192];
    while (ok && in.size() < (1u << 18) && !(start != in.npos && length != in.npos && in.size() - start >= length)) {
        if (!wait_for(s, POLLIN, until)) break;
        const int n = (int)::recv(s, b, sizeof b, 0);
        if (n > 0) in.append(b, (size_t)n);
        else if (n == 0 || !sock_waits()) break;
        if (start == in.npos && (start = in.find("\r\n\r\n")) != in.npos) {
            start += 4;
            const std::string l = between(small(in.substr(0, start)), "\r\ncontent-length:", "\r\n");
            if (!l.empty()) length = (size_t)std::max(0, atoi(l.c_str()));
        }
    }
    sock_close(s);
    if (start == in.npos || in.compare(0, 5, "HTTP/") != 0) return 0;
    if (small(in.substr(0, start)).find("transfer-encoding: chunked") == in.npos) answer = in.substr(start);
    else for (size_t p = start; p < in.size();) {
        const size_t e = in.find("\r\n", p), n = (size_t)strtoul(in.c_str() + p, nullptr, 16);
        if (e == in.npos || !n || n > in.size()) break;
        answer += in.substr(e + 2, n);
        p = e + 2 + n + 2;
    }
    return atoi(in.c_str() + in.find(' '));
}
struct Gate { Url at; std::string kind; };
inline int call(const Gate& to, const std::string& what, const std::string& args, std::string& answer) { // 0 = done, otherwise the error of the router. -1 = no answer
    const std::string body = "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + what + " xmlns:u=\"" + to.kind + "\">" + args + "</u:" + what + "></s:Body></s:Envelope>\r\n";
    const int status = ask(to.at, "POST", "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + to.kind + "#" + what + "\"\r\n", body, answer);
    if (status == 200) return 0;
    const int e = atoi(between(answer, "<errorCode>", "<").c_str());
    return e ? e : status ? status : -1;
}
// The devices in this network that say they are a router.
inline std::vector<Url> look(const std::string& where, const Door& d) {
    std::vector<Url> found;
    const Sock q = socket(AF_INET, SOCK_DGRAM, 0);
    if (q == NO_SOCK) return found;
    sock_free(q);
    sockaddr_in to{};
    to.sin_family = AF_INET; to.sin_port = htons((unsigned short)atoi(where.c_str() + where.find(':') + 1));
    inet_pton(AF_INET, where.substr(0, where.find(':')).c_str(), &to.sin_addr);
    in_addr own{};
    inet_pton(AF_INET, own_address().c_str(), &own);
    if (where[0] == '2') setsockopt(q, IPPROTO_IP, IP_MULTICAST_IF, (const char*)&own, sizeof own);
    const double start = now();
    int asked = 0;
    while (now() - start < (found.empty() ? 4. : .6) && !d.stop) {
        if (asked < 3 && now() - start >= asked * .9) {
            asked++;
            for (const char* what : {"urn:schemas-upnp-org:device:InternetGatewayDevice:1", "urn:schemas-upnp-org:device:InternetGatewayDevice:2", "urn:schemas-upnp-org:service:WANIPConnection:1"}) {
                const std::string m = "M-SEARCH * HTTP/1.1\r\nHOST: " + where + "\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: " + what + "\r\n\r\n";
                ::sendto(q, m.data(), (int)m.size(), 0, (const sockaddr*)&to, sizeof to);
            }
        }
        if (!wait_for(q, POLLIN, now() + .1)) continue;
        char b[4096], ip[64] = {};
        sockaddr_in from{};
        socklen_t size = sizeof from;
        const int n = (int)::recvfrom(q, b, sizeof b, 0, (sockaddr*)&from, &size);
        if (n <= 0) continue;
        const std::string m(b, (size_t)n), l = small(m);
        const size_t i = l.find("\r\nlocation:");
        Url u;
        if (i == l.npos || !url_read(between(m.substr(i + 2) + "\r\n", ":", "\r\n"), u)) continue;
        if (!inet_ntop(AF_INET, &from.sin_addr, ip, sizeof ip) || u.host != ip) continue; // it may only talk about itself
        bool known = false;
        for (auto& f : found) known = known || (f.host == u.host && f.port == u.port && f.path == u.path);
        if (!known && found.size() < 8) found.push_back(u);
    }
    sock_close(q);
    return found;
}
inline bool gate(const Url& at, Gate& to) { // what the router calls the part that opens ports
    std::string xml;
    if (ask(at, "GET", "", "", xml) != 200) return false;
    for (const char* kind : {"WANIPConnection:2", "WANIPConnection:1", "WANPPPConnection:1"}) for (size_t p = 0; (p = xml.find("<service>", p)) != xml.npos; p++) {
        const std::string s = xml.substr(p, std::min(xml.find("</service>", p), xml.size()) - p);
        to.kind = std::string("urn:schemas-upnp-org:service:") + kind;
        if (between(s, "<serviceType>", "<") != to.kind) continue;
        const std::string c = between(s, "<controlURL>", "<");
        if (c.empty()) continue;
        if (small(c.substr(0, 7)) == "http://") { if (!url_read(c, to.at) || to.at.host != at.host) continue; }
        else { to.at = at; to.at.path = c[0] == '/' ? c : "/" + c; bool ok = true; for (char k : to.at.path) ok = ok && (unsigned char)k > 32; if (!ok) continue; }
        return true;
    }
    return false;
}
inline int open(const Gate& to, const std::string& own, int port, int outside, int seconds) {
    std::string a;
    return call(to, "AddPortMapping", "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(outside) + "</NewExternalPort><NewProtocol>TCP</NewProtocol><NewInternalPort>" + std::to_string(port) + "</NewInternalPort><NewInternalClient>" + own +
        "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>MeGUI</NewPortMappingDescription><NewLeaseDuration>" + std::to_string(seconds) + "</NewLeaseDuration>", a);
}
inline void run(std::shared_ptr<Door> d, const std::string where, int port) { // the thread: opens the port, keeps it open, closes it at the end
    auto no = [&](const char* why) { d->why = why; d->state = 2; d->done = true; };
    Gate to;
    bool have = false, any = false;
    std::string a;
    for (auto& u : look(where, *d)) { any = true; if ((have = gate(u, to))) break; }
    if (!have) return no(any ? "The router does not let programs open a port" : "No router answered. UPnP may be turned off in it");
    if (call(to, "GetExternalIPAddress", "", a) != 0) return no("The router does not tell its address");
    const std::string outside = between(a, "<NewExternalIPAddress>", "<");
    if (!public_address(outside)) return no("Your internet provider gives you no address of your own");
    const std::string own = own_address(to.at.host.c_str());
    std::random_device r;
    int lease = 3600, at = port, e = 0;
    for (int k = 0; k < 6 && !d->stop; k++) {
        e = open(to, own, port, at, lease);
        if (e == 725 && lease) { lease = 0; e = open(to, own, port, at, 0); } // it only knows ports that stay open
        if (e != 718) break;                                                  // taken by somebody else
        at = 20000 + (int)(r() % 40000);
    }
    if (e) return no(d->stop ? "" : "The router did not open a port");
    if (!d->stop) { d->address = outside; d->port = at; d->state = 1; }
    for (double renew = now() + 1500; !d->stop; std::this_thread::sleep_for(std::chrono::milliseconds(100))) if (lease && now() > renew) { open(to, own, port, at, lease); renew = now() + 1500; }
    call(to, "DeletePortMapping", "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(at) + "</NewExternalPort><NewProtocol>TCP</NewProtocol>", a);
    d->done = true;
}

} // namespace router
} // namespace mg
