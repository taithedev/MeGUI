// A meeting point for when the router of the host lets nobody in: both sides call the relay, and it passes on what they say to each other.
// It never gets the code, so all it sees is encrypted. The program is tools/relay.cpp.
// The first line of a connection says what it wants: "host ROOM KEY", "member ROOM" or "take ROOM KEY NUMBER", after the words in RELAY_HELLO.
#pragma once
#include "net.h"
#include <algorithm>
#include <map>
#include <memory>
#include <sstream>
#include <vector>

namespace mg {

const char RELAY_HELLO[] = "MeGUI relay 1 ";
const int RELAY_PORT = 47100;

struct Relay {
    enum Role { NEW, HOST, WAITS, TALKS };
    struct Line {
        Sock s = NO_SOCK; std::string in, out, room, key; // in: arrived and not passed on yet
        Role role = NEW; int id = 0; Line* other = nullptr; unsigned from = 0;
        double since = now(), heard = now(); bool dead = false;
        ~Line() { if (s != NO_SOCK) sock_close(s); }
    };
    Sock ear = NO_SOCK;
    std::vector<std::unique_ptr<Line>> lines;
    std::map<std::string, Line*> rooms;
    int next = 0;
    size_t most = 1000, mostEach = 60, mostRooms = 300; // connections, those from one address, forms at the same time
    static constexpr size_t BUFFER = 1u << 18;

    ~Relay() { lines.clear(); if (ear != NO_SOCK) sock_close(ear); }
    bool open(int port, bool local = false) { return net_start() && (ear = sock_listen(port, local)) != NO_SOCK; }
    static void sorry(Line& l, char why) { l.out += std::string("\3\0\0\0X", 5) + why + '0'; l.role = TALKS; } // as a host would say it, see collab.cpp. Then it is over
    void hello(Line& l) {
        const size_t e = l.in.find('\n');
        if (e == l.in.npos) { l.dead = l.in.size() > 200; return; }
        std::istringstream r(l.in.substr(0, e));
        l.in.erase(0, e + 1);
        std::string a, b, c, what, room, key;
        int id = 0;
        r >> a >> b >> c >> what >> room >> key >> id;
        if (a + " " + b + " " + c + " " != RELAY_HELLO || room.size() != 32) { l.dead = true; return; }
        auto it = rooms.find(room);
        if (what == "host" && key.size() == 32) {
            if (it != rooms.end() && it->second->key != key) { l.dead = true; return; }
            if (it == rooms.end() && rooms.size() >= mostRooms) { l.out += "full\n"; l.role = TALKS; return; }
            if (it != rooms.end()) it->second->dead = true; // the same host again, after its connection was lost
            l.role = HOST; l.room = room; l.key = key; rooms[room] = &l;
            l.out += "ok\n";
        } else if (what == "member") {
            size_t there = 0;
            for (auto& q : lines) there += q->room == room && q->role != HOST;
            if (it == rooms.end()) { sorry(l, '4'); return; }
            if (there >= 12) { sorry(l, '5'); return; }
            l.role = WAITS; l.room = room; l.id = ++next;
            it->second->out += "new " + std::to_string(l.id) + "\n";
        } else if (what == "take" && it != rooms.end() && it->second->key == key) {
            for (auto& q : lines) if (q->role == WAITS && q->id == id && q->room == room) { l.other = q.get(); q->other = &l; l.role = q->role = TALKS; l.room = room; return; }
            l.dead = true;
        } else l.dead = true;
    }
    void step(int ms) {
        std::vector<pollfd> p(lines.size() + 1);
        p[0].fd = ear; p[0].events = POLLIN;
        for (size_t k = 0; k < lines.size(); k++) {
            Line& l = *lines[k];
            p[k + 1].fd = l.s;
            p[k + 1].events = (short)((l.in.size() < BUFFER ? POLLIN : 0) | (l.out.empty() ? 0 : POLLOUT)); // whoever is faster than the other side waits
        }
        if (sock_poll(p.data(), p.size(), ms) < 0) return;
        const double t = now();
        for (size_t k = 0; k < lines.size(); k++) {
            Line& l = *lines[k];
            if (p[k + 1].revents & (POLLIN | POLLHUP | POLLERR)) {
                char b[16384];
                const int n = l.in.size() < BUFFER ? (int)::recv(l.s, b, sizeof b, 0) : -2;
                if (n > 0) { l.in.append(b, (size_t)n); l.heard = t; }
                else if (n == 0 || (n == -1 && !sock_waits()) || (n == -2 && p[k + 1].revents & (POLLHUP | POLLERR))) l.dead = true;
            }
            if (l.role == NEW) { if (!l.in.empty()) hello(l); }
            else if (l.role == HOST) { for (size_t e; (e = l.in.find('\n')) != l.in.npos; l.in.erase(0, e + 1)) l.out += ".\n"; if (l.in.size() > 200 || l.out.size() > BUFFER) l.dead = true; } // it says that it is still there
            else if (l.role == WAITS) { if (l.in.size() > 2048) l.dead = true; }
            else if (!l.other) l.in.clear();
        }
        for (auto& l : lines) if (l->other && !l->in.empty() && l->other->out.size() < BUFFER) { l->other->out += l->in; l->in.clear(); }
        for (auto& q : lines) {
            Line& l = *q;
            while (!l.out.empty()) {
                const int n = (int)::send(l.s, l.out.data(), (int)std::min<size_t>(l.out.size(), 1 << 16), SEND_FLAGS);
                if (n > 0) { l.out.erase(0, (size_t)n); continue; }
                if (!sock_waits()) { l.dead = true; l.out.clear(); }
                break;
            }
            if (l.role == TALKS && !l.other && l.out.empty()) l.dead = true; // the other side is gone and everything was said
            if (t - l.heard > 90 || (l.role != HOST && l.role != TALKS && t - l.since > 12)) l.dead = true;
        }
        for (size_t k = 0; k < lines.size();) {
            Line& l = *lines[k];
            if (!l.dead) { k++; continue; }
            if (l.other) { l.other->out += l.in; l.other->other = nullptr; }
            auto it = rooms.find(l.room);
            if (it != rooms.end() && it->second == &l) rooms.erase(it);
            lines.erase(lines.begin() + (long)k);
        }
        for (int k = 0; k < 32 && p[0].revents; k++) {
            sockaddr_in a{};
            socklen_t size = sizeof a;
            const Sock q = accept(ear, (sockaddr*)&a, &size);
            if (q == NO_SOCK) break;
            size_t same = 0;
            for (auto& l : lines) same += l->from == a.sin_addr.s_addr;
            if (lines.size() >= most || same >= mostEach) { sock_close(q); continue; }
            sock_set_up(q);
            auto l = std::make_unique<Line>();
            l->s = q; l->from = a.sin_addr.s_addr;
            lines.push_back(std::move(l));
        }
    }
};

} // namespace mg
