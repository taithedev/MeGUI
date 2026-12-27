// Working on one form together. One member is the host: every change goes there, is put in order and goes on to the others.
// What others send is never trusted: everything has a limit, and only properties a form file can have get into the form.
#include "collab.h"
#include "secure.h"
#include <atomic>
#include <chrono>
#include <deque>
#include <random>
#include <set>
#ifndef __EMSCRIPTEN__
#include "relay.h"
#include "router.h"
#endif


namespace mg {

// ---- the form as data --------------------------------------------------------------------------------

namespace {

const size_t MOST_CONTROLS = 5000;

bool good_name(const std::string& s) {
    if (s.empty() || s.size() > 80 || isdigit((unsigned char)s[0])) return false;
    for (char c : s) if (!isalnum((unsigned char)c) && c != '_') return false;
    return true;
}
int kind_of(const std::string& id) { for (int k = 0; k < F_KIND_COUNT; k++) if (id == FORM_KINDS[k].id) return k; return -1; }
bool known_key(const std::string& k) {
    if (k == "in" || k == "at" || k == "size") return true;
    for (const char* q : FORM_KEYS) if (k == q) return true;
    return false;
}
bool known_head(const std::string& k) { for (const char* q : FORM_HEAD_KEYS) if (k == q) return true; return false; }
std::vector<const char*> item_keys() { std::vector<const char*> k = FORM_KEYS; k.push_back("at"); k.push_back("size"); return k; }
const FormItem& normal(int kind) { // a new control of this kind
    static const std::vector<FormItem> all = [] { std::vector<FormItem> v((size_t)F_KIND_COUNT); for (int k = 0; k < F_KIND_COUNT; k++) form_fresh(v[(size_t)k], k); return v; }();
    return all[(size_t)kind];
}

void put_text(std::string& o, const std::string& s) { const size_t n = s.size(); for (int k = 0; k < 4; k++) o += (char)(n >> (8 * k) & 255); o += s; }
void put_int(std::string& o, int v) { for (int k = 0; k < 4; k++) o += (char)((unsigned)v >> (8 * k) & 255); }
struct Reader { // nothing is read beyond the end
    const std::string& s; size_t p = 0; bool ok = true;
    explicit Reader(const std::string& t, size_t at = 0) : s(t), p(at) {}
    unsigned raw() { if (!ok || s.size() - p < 4) { ok = false; return 0; } unsigned v = 0; for (int k = 0; k < 4; k++) v |= (unsigned)(unsigned char)s[p + (size_t)k] << (8 * k); p += 4; return v; }
    int number() { return (int)raw(); }
    std::string text(size_t most) { const unsigned n = raw(); if (!ok || n > most || n > s.size() - p) { ok = false; return ""; } std::string o = s.substr(p, n); p += n; return o; }
};
std::string props_text(const std::map<std::string, std::string>& m) { std::string o; put_int(o, (int)m.size()); for (auto& q : m) { put_text(o, q.first); put_text(o, q.second); } return o; }
bool props_read(const std::string& s, std::map<std::string, std::string>& m) {
    Reader r(s);
    const int n = r.number();
    if (n < 0 || n > 100) return false;
    for (int k = 0; k < n && r.ok; k++) { std::string key = r.text(64), v = r.text(1 << 20); if (r.ok && known_key(key)) m[key] = v; }
    return r.ok;
}
std::vector<std::string> lines_of(const std::string& s) { return form_lines(s); }
std::string lines_join(const std::vector<std::string>& v) { std::string o; for (auto& s : v) { o += s; o += '\n'; } return o; }

std::string doc_unique(const Doc& d, const std::set<std::string>& also, const std::string& base) { // as form_unique does it
    std::string n = base, o = base;
    auto taken = [&] { return d.nodes.count(o) || also.count(o); };
    if (!taken()) return o;
    while (!n.empty() && isdigit((unsigned char)n.back())) n.pop_back();
    if (n.empty()) n = "c";
    for (int k = 2; taken(); k++) o = n + std::to_string(k);
    return o;
}
void doc_rename(Doc& d, const std::string& a, const std::string& b) {
    auto it = d.nodes.find(a);
    if (it == d.nodes.end() || a == b || d.nodes.count(b)) return;
    d.nodes[b] = std::move(it->second);
    d.nodes.erase(a);
    for (auto& n : d.nodes) { auto in = n.second.props.find("in"); if (in != n.second.props.end() && in->second == a) in->second = b; }
    for (auto& s : d.order) if (s == a) s = b;
}
void doc_order(Doc& d, const std::vector<std::string>& wish) { // those that are named trade places, the others stay where they are
    std::vector<std::string> w;
    std::set<std::string> seen;
    for (auto& s : wish) if (d.nodes.count(s) && seen.insert(s).second) w.push_back(s);
    size_t k = 0;
    for (auto& s : d.order) if (seen.count(s)) s = w[k++];
}
void doc_remove(Doc& d, const std::string& name) { // with what is inside
    std::vector<std::string> todo{name};
    while (!todo.empty()) {
        const std::string n = todo.back();
        todo.pop_back();
        if (!d.nodes.erase(n)) continue;
        d.order.erase(std::remove(d.order.begin(), d.order.end(), n), d.order.end());
        for (auto& q : d.nodes) { auto in = q.second.props.find("in"); if (in != q.second.props.end() && in->second == n) todo.push_back(q.first); }
    }
}
void apply_one(Doc& d, const Op& o) {
    auto put = [](std::map<std::string, std::string>& m, const std::string& k, const std::string& v) { if (v.empty()) m.erase(k); else m[k] = v; };
    switch (o.kind) {
    case Op::Set: { auto it = d.nodes.find(o.name); if (it != d.nodes.end() && known_key(o.key)) put(it->second.props, o.key, o.value); break; }
    case Op::Add: {
        if (!good_name(o.name) || kind_of(o.key) < 0 || (!d.nodes.count(o.name) && d.nodes.size() >= MOST_CONTROLS)) break;
        DocNode n;
        n.kind = o.key;
        if (!props_read(o.value, n.props)) break;
        if (!d.nodes.count(o.name)) d.order.push_back(o.name);
        d.nodes[o.name] = std::move(n);
        break;
    }
    case Op::Remove: doc_remove(d, o.name); break;
    case Op::Rename: if (good_name(o.value)) doc_rename(d, o.name, o.value); break;
    case Op::Order: doc_order(d, lines_of(o.name)); break;
    case Op::Head: if (known_head(o.key)) put(d.head, o.key, o.value); break;
    default: break;
    }
}

} // namespace

Doc doc_of(const Form& f) {
    Doc d;
    static const Form fresh;
    for (const char* k : FORM_HEAD_KEYS) { std::string v = form_head(f, k); if (v != form_head(fresh, k)) d.head[k] = v.empty() ? "\x01" : v; }
    std::map<int, std::vector<const FormItem*>> in;
    std::map<int, const FormItem*> ids;
    for (auto& i : f.items) { in[i.parent].push_back(&i); ids[i.id] = &i; }
    const auto keys = item_keys();
    std::function<void(int, int)> walk = [&](int parent, int depth) {
        if (depth > 32) return;
        for (const FormItem* i : in[parent]) {
            DocNode n;
            n.kind = FORM_KINDS[i->kind].id;
            const FormItem& usual = normal(i->kind);
            for (const char* k : keys) {
                if (i->kind == F_TABS && !strcmp(k, "value")) continue; // which tab somebody looks at is their own business
                std::string v = form_prop(*i, k);
                if (v != form_prop(usual, k)) n.props[k] = v.empty() ? "\x01" : v; // \x01: empty on purpose
            }
            if (parent) n.props["in"] = ids[parent]->name;
            d.order.push_back(i->name);
            d.nodes[i->name] = std::move(n);
            walk(i->id, depth + 1);
        }
    };
    walk(0, 0);
    return d;
}
void form_adopt(Form& f, const Doc& d, const Names& moved) {
    std::map<std::string, const FormItem*> old;
    for (auto& i : f.items) { auto m = moved.find(i.name); old[m == moved.end() ? i.name : m->second] = &i; }
    static const Form fresh;
    for (const char* k : FORM_HEAD_KEYS) { auto it = d.head.find(k); const std::string v = it == d.head.end() ? form_head(fresh, k) : it->second == "\x01" ? "" : it->second; if (form_head(f, k) != v) form_head_set(f, k, v); }
    std::vector<FormItem> items;
    std::map<std::string, int> ids;
    for (auto& name : d.order) {
        auto it = d.nodes.find(name);
        if (it == d.nodes.end() || ids.count(name)) continue;
        const int kind = kind_of(it->second.kind);
        if (kind < 0) continue;
        FormItem i;
        form_fresh(i, kind);
        i.name = name;
        auto o = old.find(name);
        const bool same = o != old.end() && o->second->kind == kind;
        i.id = same ? o->second->id : f.next++;
        std::string value; bool has = false;
        for (auto& p : it->second.props) {
            const std::string v = p.second == "\x01" ? "" : p.second;
            if (p.first == "value") { value = v; has = true; } else if (p.first != "in") form_prop_set(f, i, p.first, v);
        }
        if (has) form_prop_set(f, i, "value", value);
        if (same) { i.shown = o->second->shown; i.inner = o->second->inner; i.high = o->second->high; if (kind == F_TABS) i.num[0] = o->second->num[0]; }
        ids[name] = i.id;
        items.push_back(std::move(i));
    }
    // who is in whom: only boxes that exist, never in a circle, not too deep
    std::map<int, FormItem*> by;
    for (auto& i : items) by[i.id] = &i;
    for (auto& i : items) {
        const auto& p = d.nodes.at(i.name).props;
        auto in = p.find("in");
        auto box = in == p.end() ? ids.end() : ids.find(in->second);
        if (box == ids.end() || !FORM_KINDS[by[box->second]->kind].box) { if (in != p.end()) i.page = 0; continue; }
        int up = box->second, depth = 0;
        while (up && up != i.id && depth < 30) { up = by[up]->parent; depth++; }
        if (!up) i.parent = box->second; else i.page = 0;
    }
    f.items = std::move(items);
}
bool doc_read(Doc& d, const std::string& text) {
    Form f; std::string err;
    if (!form_parse(f, text.c_str(), err)) return false;
    d = doc_of(f);
    return true;
}
std::string doc_text(const Doc& d) { Form f; form_adopt(f, d); return form_text(f); }

Ops doc_diff(const Doc& from, const Doc& b, const Names& renamed) {
    Ops o;
    Doc a = from;
    auto say = [&](Op q) { apply_one(a, q); o.push_back(std::move(q)); };
    for (auto& r : renamed) if (a.nodes.count(r.first) && !a.nodes.count(r.second)) say({Op::Rename, r.first, "", r.second});
    std::vector<std::string> gone;
    for (auto& n : a.nodes) { auto it = b.nodes.find(n.first); if (it == b.nodes.end() || it->second.kind != n.second.kind) gone.push_back(n.first); }
    for (auto& s : b.order) { // out of a box that goes away first, so it does not go with it
        auto x = a.nodes.find(s);
        const auto y = b.nodes.find(s);
        if (x == a.nodes.end() || y == b.nodes.end() || x->second.kind != y->second.kind) continue;
        const std::string in = x->second.props.count("in") ? x->second.props["in"] : "", to = y->second.props.count("in") ? y->second.props.at("in") : "";
        if (in != to && std::find(gone.begin(), gone.end(), in) != gone.end()) say({Op::Set, s, "in", ""});
    }
    for (auto& s : gone) if (a.nodes.count(s)) say({Op::Remove, s, "", ""});
    for (auto& s : b.order) {
        const DocNode& n = b.nodes.at(s);
        auto it = a.nodes.find(s);
        if (it == a.nodes.end()) { say({Op::Add, s, n.kind, props_text(n.props)}); continue; }
        const auto was = it->second.props;
        for (auto& p : was) if (!n.props.count(p.first)) say({Op::Set, s, p.first, ""});
        for (auto& p : n.props) { auto w = was.find(p.first); if (w == was.end() || w->second != p.second) say({Op::Set, s, p.first, p.second}); }
    }
    if (a.order != b.order) say({Op::Order, lines_join(b.order), "", ""});
    const auto head = a.head;
    for (auto& p : head) if (!b.head.count(p.first)) say({Op::Head, "", p.first, ""});
    for (auto& p : b.head) { auto w = head.find(p.first); if (w == head.end() || w->second != p.second) say({Op::Head, "", p.first, p.second}); }
    return o;
}
void doc_apply(Doc& d, const Ops& ops) { for (auto& o : ops) apply_one(d, o); }
static void rename_in(Op& o, const Names& m) {
    auto to = [&](std::string& s) { auto it = m.find(s); if (it != m.end()) s = it->second; };
    if (m.empty()) return;
    if (o.kind == Op::Order) { auto v = lines_of(o.name); for (auto& s : v) to(s); o.name = lines_join(v); return; }
    if (o.kind == Op::Head) return;
    to(o.name);
    if (o.kind == Op::Set && o.key == "in") to(o.value);
    if (o.kind == Op::Add) { std::map<std::string, std::string> p; if (props_read(o.value, p) && p.count("in")) { to(p["in"]); o.value = props_text(p); } }
}
void ops_rename(Ops& ops, const Names& names) { for (auto& o : ops) rename_in(o, names); }
void doc_merge(Doc& d, Ops& ops, Names& moved) {
    Names now; // for what follows in here
    std::set<std::string> also; // names these changes will still use
    for (auto& o : ops) { if (o.kind == Op::Add) also.insert(o.name); if (o.kind == Op::Rename) also.insert(o.value); }
    for (auto& o : ops) {
        rename_in(o, now);
        std::string* name = o.kind == Op::Add ? &o.name : o.kind == Op::Rename ? &o.value : nullptr;
        if (name && good_name(*name) && d.nodes.count(*name) && !(o.kind == Op::Rename && o.name == *name)) {
            const std::string was = *name, to = doc_unique(d, also, was);
            now[was] = to; moved[was] = to; *name = to;
        } else if (name) now.erase(*name);
        apply_one(d, o);
    }
}

bool collab_local = false;
std::string collab_router = "239.255.255.250:1900";
Col member_color(int id) { static const u32 c[] = {0x3B82F6FF, 0xF97316FF, 0x22C55EFF, 0xD946EFFF, 0xEAB308FF}; return hex(c[(id < 0 ? 0 : id) % 5]); }

// ---- the network --------------------------------------------------------------------------------------------

namespace {

std::string g_member_name(std::string s) { // fit to be shown: one short line
    std::string o;
    for (char c : s) if ((unsigned char)c >= 32 && c != 127) o += c;
    while (!o.empty() && o.front() == ' ') o.erase(0, 1);
    if (o.size() > 40) { o.resize(40); while (!o.empty() && ((unsigned char)o.back() & 0xC0) == 0x80) o.pop_back(); if (!o.empty() && (unsigned char)o.back() >= 0xC0) o.pop_back(); }
    return o.empty() ? "Somebody" : o;
}

#ifndef __EMSCRIPTEN__

const char LETTERS[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // 32 that cannot be mixed up

const char PROTOCOL[] = "MeGUI together 2";
const size_t CODE_LETTERS = 26; // 130 bits: nobody can try them all, also not later with a recording of what was sent
const size_t MOST_MESSAGE = 8u << 20, MOST_WAITING = 32u << 20;

struct Peer { // a connection that never makes anybody wait
    Sock s = NO_SOCK;
    std::string in, out, nonce;
    bool on = false, dead = false, last = false; // on: let in. last: close it when everything is sent
    int id = -1;
    double since = now(), heard = now(), said = 0;
    std::string lock, unlock; unsigned locked = 0, unlocked = 0; // from the moment both know the code everything is encrypted. The numbers never come twice with a key
    static std::string count(unsigned n) { std::string o(12, '\0'); for (int k = 0; k < 4; k++) o[(size_t)k] = (char)(n >> (8 * k) & 255); return o; }
    void keys(const std::string& code, const std::string& host, const std::string& member, bool hosting) {
        lock = proof(code, "from member" + host + member); unlock = proof(code, "from host" + host + member);
        if (hosting) std::swap(lock, unlock);
    }
    ~Peer() { if (s != NO_SOCK) sock_close(s); }
    void send(char type, const std::string& body) {
        if (dead || last) return;
        if (lock.empty()) { put_int(out, (int)body.size() + 1); out += type; out += body; }
        else { put_int(out, (int)body.size() + 18); out += 'S'; out += seal(lock, count(locked++), "S", type + body); }
        said = now();
        if (out.size() > MOST_WAITING) dead = true; // does not listen
    }
    void pump() {
        if (dead || s == NO_SOCK) return;
        char b[16384];
        for (int k = 0; k < 64 && !last; k++) {
            const int n = (int)::recv(s, b, sizeof b, 0);
            if (n > 0) { in.append(b, (size_t)n); heard = now(); if (in.size() > (on ? MOST_MESSAGE + 64 + sizeof b : 2048u)) { if (!on) { dead = true; return; } break; } continue; }
            if (n == 0 || !sock_waits() || refused()) dead = true;
            break;
        }
        flush();
    }
    bool refused() { // a connection that could not be made
        int e = 0;
        socklen_t n = sizeof e;
        return getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&e, &n) == 0 && e != 0;
    }
    void flush() {
        while (!out.empty() && s != NO_SOCK) {
            const int n = (int)::send(s, out.data(), (int)std::min<size_t>(out.size(), 1 << 16), SEND_FLAGS);
            if (n > 0) { out.erase(0, (size_t)n); continue; }
            if (!sock_waits()) dead = true;
            break;
        }
        if (last && out.empty()) dead = true;
    }
    bool take(char& type, std::string& body) {
        if (in.size() < 5) return false;
        size_t n = 0;
        for (int k = 0; k < 4; k++) n |= (size_t)(unsigned char)in[(size_t)k] << (8 * k);
        if (n < 1 || n > (on ? MOST_MESSAGE + 64 : 1024)) { dead = true; return false; }
        if (in.size() < 4 + n) return false;
        type = in[4]; body = in.substr(5, n - 1);
        in.erase(0, 4 + n);
        if (unlock.empty()) return type != 'S';
        if (type == 'X' && !unlocked) return true; // a refusal comes before the other side has a key. Afterwards nobody else can say anything
        std::string t;
        if (type != 'S' || !unseal(unlock, count(unlocked++), "S", body, t) || t.empty()) { dead = true; return false; }
        type = t[0]; body = t.substr(1);
        return true;
    }
};

void put_ops(std::string& o, const Ops& ops) { put_int(o, (int)ops.size()); for (auto& q : ops) { o += (char)q.kind; put_text(o, q.name); put_text(o, q.key); put_text(o, q.value); } }
bool read_ops(Reader& r, Ops& ops) {
    const int n = r.number();
    if (!r.ok || n < 0 || n > 200000) return false;
    for (int k = 0; k < n; k++) {
        if (r.p >= r.s.size()) return false;
        Op q;
        q.kind = (unsigned char)r.s[r.p++];
        q.name = r.text(1 << 20); q.key = r.text(64); q.value = r.text(4 << 20);
        if (!r.ok || q.kind >= Op::Count) return false;
        ops.push_back(std::move(q));
    }
    return true;
}
std::string presence_text(int id, const Presence& p) {
    std::string o;
    put_int(o, id); put_int(o, p.pointer); put_int(o, (int)lroundf(clampf(p.x, -1e6f, 1e6f) * 8)); put_int(o, (int)lroundf(clampf(p.y, -1e6f, 1e6f) * 8)); put_int(o, p.mode);
    put_text(o, p.doing); put_int(o, (int)std::min<size_t>(p.picked.size(), 200));
    for (size_t k = 0; k < p.picked.size() && k < 200; k++) put_text(o, p.picked[k]);
    return o;
}
bool presence_read(const std::string& s, int& id, Presence& p) {
    Reader r(s);
    id = r.number(); p.pointer = r.number() != 0; p.x = (float)r.number() / 8; p.y = (float)r.number() / 8; p.mode = std::max(0, std::min(4, r.number()));
    p.doing = r.text(400);
    p.doing = p.doing.empty() ? "" : g_member_name(p.doing); // one line without anything odd in it
    const int n = r.number();
    if (!r.ok || n < 0 || n > 200) return false;
    for (int k = 0; k < n; k++) { p.picked.push_back(r.text(100)); if (!r.ok) return false; }
    return true;
}

struct Finder { std::atomic<int> state{0}; sockaddr_storage at{}; int size = 0; }; // 0 looking, 1 found, 2 not

struct Session {
    std::string form, code, name, note, address; // note: what happened, for people
    int state = MG_COLLAB_OFF, port = 0, me = 0;
    Sock ear = NO_SOCK;
    std::vector<std::unique_ptr<Peer>> peers; // of the host: the others. Of the others: the host
    std::vector<Member> members;
    CollabNews news;
    Doc doc; // as everybody has it
    int version = 0;
    struct Renamed { int version; std::string a, b; };
    std::deque<Renamed> renames; // for changes that were made before their author knew the new name
    Names sent;                  // names in what is on its way that changed here meanwhile
    Ops flying; int seq = 0; bool waits = false;
    std::map<int, std::string> known; // the names of the controls when they were the same everywhere
    double synced = 0, told = 0;
    Presence mine; std::string mineSaid;
    std::shared_ptr<Finder> finder;
    std::string nonce;
    int most = COLLAB_MOST; // members
    std::shared_ptr<Door> door; std::string outside; // open to the internet, and how it is reached there
    bool relay = false, reached = false; std::unique_ptr<Peer> control; std::string room, key; double retry = 0, ping = 0; Finder at; // with a relay in between
    void changed(int author, Ops ops) { // for the designer. A program without one never asks, so it does not pile up
        if (ops.empty()) return;
        if (news.changes.size() >= 2000) { news.changes.clear(); news.fresh = true; }
        news.changes.push_back({author, std::move(ops)});
    }
    ~Session() { if (ear != NO_SOCK) sock_close(ear); }
};
std::map<std::string, std::unique_ptr<Session>>& sessions() { static std::map<std::string, std::unique_ptr<Session>> s; return s; }
Session* find(const std::string& form) { auto it = sessions().find(form); return it == sessions().end() ? nullptr : it->second.get(); }

void tell(Session& s, int id, const std::string& t) { if (s.news.lines.size() < 200) s.news.lines.push_back({id, t}); }
void remember(Session& s, const Form& f) { s.known.clear(); for (auto& i : f.items) if (s.doc.nodes.count(i.name)) s.known[i.id] = i.name; }
Ops local_changes(Session& s, const Form& f, const Doc& is) {
    Names r;
    for (auto& i : f.items) { auto k = s.known.find(i.id); if (k != s.known.end() && k->second != i.name && !is.nodes.count(k->second) && !s.doc.nodes.count(i.name)) r[k->second] = i.name; }
    return doc_diff(s.doc, is, r);
}
void log_renames(Session& s, const Ops& ops) { for (auto& o : ops) if (o.kind == Op::Rename) s.renames.push_back({s.version, o.name, o.value}); while (s.renames.size() > 2000) s.renames.pop_front(); }
std::string change_text(int version, int author, int seq, const Names& moved, const Ops& ops) {
    std::string o;
    put_int(o, version); put_int(o, author); put_int(o, seq); put_int(o, (int)moved.size());
    for (auto& m : moved) { put_text(o, m.first); put_text(o, m.second); }
    put_ops(o, ops);
    return o;
}
void everybody(Session& s, char type, const std::string& body, const Peer* but = nullptr) { for (auto& p : s.peers) if (p->on && p.get() != but) p->send(type, body); }
void say_members(Session& s) {
    std::string o;
    put_int(o, (int)s.members.size());
    for (auto& m : s.members) { put_int(o, m.id); put_text(o, m.name); }
    put_int(o, s.most);
    everybody(s, 'M', o);
}
void host_flush(Session& s, Form& f) { // what the host changed goes out before anything else comes in
    const Doc is = doc_of(f);
    if (is == s.doc) return;
    const Ops ops = local_changes(s, f, is);
    s.version++;
    doc_apply(s.doc, ops);
    log_renames(s, ops);
    remember(s, f);
    everybody(s, 'O', change_text(s.version, s.me, 0, {}, ops));
}
void host_change(Session& s, Form& f, Peer& p, const std::string& body) {
    Reader r(body);
    const int seq = r.number(), base = r.number();
    Ops ops;
    if (!read_ops(r, ops)) { p.dead = true; return; }
    host_flush(s, f);
    std::set<std::string> added; // a new control can have a name that was just given up
    for (auto& o : ops) if (o.kind == Op::Add) added.insert(o.name); else if (o.kind == Op::Rename) added.insert(o.value);
    for (auto& k : s.renames) if (k.version > base && !added.count(k.a)) ops_rename(ops, {{k.a, k.b}});
    Names moved;
    doc_merge(s.doc, ops, moved);
    s.version++;
    log_renames(s, ops);
    Names names;
    for (auto& o : ops) if (o.kind == Op::Rename) { bool chain = false; for (auto& n : names) if (n.second == o.name) { n.second = o.value; chain = true; } if (!chain) names[o.name] = o.value; }
    form_adopt(f, s.doc, names);
    remember(s, f);
    everybody(s, 'O', change_text(s.version, p.id, seq, moved, ops));
    s.changed(p.id, std::move(ops));
}
void member_change(Session& s, Form& f, Peer& p, const std::string& body) {
    Reader r(body);
    const int version = r.number(), author = r.number(), seq = r.number(), n = r.number();
    Names moved;
    if (n < 0 || n > 10000) { p.dead = true; return; }
    for (int k = 0; k < n && r.ok; k++) { std::string a = r.text(100), b = r.text(100); moved[a] = b; }
    Ops ops;
    if (!r.ok || !read_ops(r, ops) || version != s.version + 1) { p.dead = true; return; }
    const Doc is = doc_of(f);
    s.version = version;
    if (author == s.me) { // your own, as the host understood it. The form has them already, only names can differ
        const Ops was = std::move(s.flying);
        s.flying.clear(); s.waits = false;
        doc_apply(s.doc, ops);
        Names names;
        for (auto& m : moved) { auto k = s.sent.find(m.first); const std::string at = k == s.sent.end() ? m.first : k->second; if (at != m.second) names[at] = m.second; s.sent.erase(m.first); }
        for (auto& k : s.sent) if (!moved.count(k.first)) names[k.second] = k.first; // renamed here for nothing
        s.sent.clear();
        Doc want = is;
        for (auto& m : names) doc_rename(want, m.first, m.second);
        if (doc_diff(s.doc, want) == was && !was.empty()) want = s.doc; // the host will not have it
        if (!(want == is)) { s.changed(author, doc_diff(is, want, names)); form_adopt(f, want, names); }
        remember(s, f);
        (void)seq;
        return;
    }
    Ops mine = local_changes(s, f, is);
    Names theirs;
    for (auto& o : ops) if (o.kind == Op::Rename) { bool chain = false; for (auto& t : theirs) if (t.second == o.name) { t.second = o.value; chain = true; } if (!chain) theirs[o.name] = o.value; }
    doc_apply(s.doc, ops);
    std::set<std::string> fresh;
    for (auto& o : mine) if (o.kind == Op::Add) fresh.insert(o.name);
    Names old; // theirs, but not for new controls here that happen to have such a name
    for (auto& t : theirs) if (!fresh.count(t.first)) old.insert(t);
    ops_rename(mine, old);
    Names away, all; // where the names of the form go
    Doc now = s.doc;
    doc_merge(now, mine, away);
    Names my;
    for (auto& o : mine) if (o.kind == Op::Rename) my[o.name] = o.value;
    for (auto& i : f.items) {
        std::string to = i.name;
        if (fresh.count(i.name)) { auto k = away.find(i.name); if (k != away.end()) to = k->second; }
        else {
            auto k = s.known.find(i.id);
            std::string base = k != s.known.end() && k->second != i.name && !is.nodes.count(k->second) ? k->second : i.name;
            auto t = theirs.find(base); if (t != theirs.end()) base = t->second;
            auto m = my.find(base); to = m != my.end() ? m->second : base;
        }
        if (to != i.name) all[i.name] = to;
    }
    if (s.waits) for (auto& a : away) { bool had = false; for (auto& k : s.sent) if (k.second == a.first) { k.second = a.second; had = true; } if (!had) for (auto& o : s.flying) if ((o.kind == Op::Add && o.name == a.first) || (o.kind == Op::Rename && o.value == a.first)) { s.sent[a.first] = a.second; break; } }
    form_adopt(f, now, all);
    // names of the last common state, for the controls that are in it
    std::map<int, std::string> known;
    for (auto& i : f.items) { auto k = s.known.find(i.id); if (k != s.known.end()) { std::string b = k->second; auto t = theirs.find(b); if (t != theirs.end()) b = t->second; if (s.doc.nodes.count(b)) known[i.id] = b; } else if (s.doc.nodes.count(i.name)) known[i.id] = i.name; }
    s.known = std::move(known);
    Ops told; // new controls here got other names first
    for (auto& a : away) told.push_back({Op::Rename, a.first, "", a.second});
    told.insert(told.end(), ops.begin(), ops.end());
    s.changed(author, std::move(told));
}
void member_flush(Session& s, const Form& f) {
    if (s.waits || s.peers.empty()) return;
    const Doc is = doc_of(f);
    if (is == s.doc) return;
    s.flying = local_changes(s, f, is);
    if (s.flying.empty()) return;
    s.sent.clear();
    s.waits = true;
    std::string o;
    put_int(o, ++s.seq); put_int(o, s.version);
    put_ops(o, s.flying);
    s.peers[0]->send('O', o);
}
Member* member(Session& s, int id) { for (auto& m : s.members) if (m.id == id) return &m; return nullptr; }
void stop(Session& s, const std::string& why) {
    if (!why.empty()) tell(s, -1, why);
    s.note = why;
    for (auto& p : s.peers) p->flush();
    s.peers.clear(); s.members.clear(); s.finder.reset(); s.control.reset(); if (s.door) { s.door->stop = true; s.door.reset(); } s.outside.clear(); s.doc = Doc(); s.known.clear(); s.flying.clear(); s.sent.clear(); s.renames.clear();
    s.waits = false; s.state = MG_COLLAB_OFF; s.version = 0; s.code.clear();
    if (s.ear != NO_SOCK) { sock_close(s.ear); s.ear = NO_SOCK; }
}
void refuse(Peer& p, char why, int most = 0) { p.send('X', std::string(1, why) + (char)('0' + most)); p.last = true; }
std::string refusal(const std::string& b) {
    const char why = b.empty() ? 0 : b[0], most = b.size() > 1 && b[1] >= '2' && b[1] <= '9' ? b[1] : '4';
    return why == '1' ? "The host has another version of MeGUI" : why == '2' ? "That code is not right" : why == '3' ? std::string("The form already has ") + most + " members" : why == '4' ? "The host is not at that relay, or stopped sharing" : why == '5' ? "The relay is busy. Try again in a minute" : "The host said no";
}

void host_message(Session& s, Form& f, Peer& p, char type, const std::string& body) {
    if (!p.on) {
        Reader r(body);
        const std::string proto = r.text(64);
        if (type == 'J' && r.ok && proto != PROTOCOL && !proto.compare(0, 14, PROTOCOL, 14)) { refuse(p, '1'); return; }
        const std::string nonce = r.text(64), mac = r.text(64), sealed = r.text(400);
        std::string name;
        if (type != 'J' || !r.ok || nonce.size() != 16) { p.dead = true; return; }
        if (!same_secret(mac, proof(s.code, "member" + p.nonce + nonce))) { refuse(p, '2'); return; }
        p.keys(s.code, p.nonce, nonce, true);
        if (!unseal(p.unlock, Peer::count(p.unlocked++), "name", sealed, name)) { p.dead = true; return; }
        if ((int)s.members.size() >= s.most) { refuse(p, '3', s.most); return; }
        host_flush(s, f);
        int id = 0;
        while (member(s, id)) id++;
        Member m;
        m.id = id; m.name = g_member_name(name);
        s.members.push_back(m);
        std::sort(s.members.begin(), s.members.end(), [](const Member& a, const Member& b) { return a.id < b.id; });
        p.on = true; p.id = id;
        std::string o;
        put_text(o, proof(s.code, "host" + nonce + p.nonce)); put_int(o, id); put_int(o, s.version); put_text(o, doc_text(s.doc));
        p.send('W', o);
        say_members(s);
        for (auto& q : s.members) if (q.id != id) p.send('P', presence_text(q.id, q.id == s.me ? s.mine : q.at));
        tell(s, id, m.name + " joined");
        return;
    }
    if (type == 'O') host_change(s, f, p, body);
    else if (type == 'P') {
        int id = 0; Presence at;
        if (!presence_read(body, id, at)) { p.dead = true; return; }
        if (Member* m = member(s, p.id)) m->at = at; // whoever it says it is, it is the one behind this connection
        everybody(s, 'P', presence_text(p.id, at), &p);
    } else if (type == 'L') p.dead = true;
    else if (type != 'p') p.dead = true;
}
void member_message(Session& s, Form& f, Peer& p, char type, const std::string& body) {
    Reader r(body);
    if (type == 'X') { stop(s, refusal(body)); return; }
    if (type == 'H' && s.nonce.empty()) {
        const std::string proto = r.text(64), nonce = r.text(64);
        if (!r.ok || proto != PROTOCOL || nonce.size() != 16) { stop(s, "The other side is no MeGUI designer, or another version"); return; }
        p.nonce = nonce; s.nonce = random_bytes(16);
        std::string o;
        put_text(o, PROTOCOL); put_text(o, s.nonce); put_text(o, proof(s.code, "member" + p.nonce + s.nonce));
        Peer k;
        k.keys(s.code, p.nonce, s.nonce, false);
        put_text(o, seal(k.lock, Peer::count(0), "name", s.name)); // nobody on the way reads the name either
        p.send('J', o);
        p.lock = k.lock; p.unlock = k.unlock; p.locked = 1;
        p.on = true; // from now on messages may be long
        return;
    }
    if (type == 'W' && s.state == MG_COLLAB_CONNECTING && !s.nonce.empty()) {
        const std::string mac = r.text(64);
        const int id = r.number(), version = r.number();
        const std::string text = r.text(MOST_MESSAGE);
        if (!r.ok || !same_secret(mac, proof(s.code, "host" + s.nonce + p.nonce)) || id < 1 || id >= COLLAB_MOST) { stop(s, "The other side does not know the code"); return; }
        Form n; std::string err;
        if (!form_parse(n, text.c_str(), err)) { stop(s, "The form of the host cannot be read"); return; }
        s.doc = doc_of(n);
        n.name = f.name; n.path.clear(); n.next = std::max(n.next, f.next); // numbers of the old form are not used again
        for (auto& i : n.items) { i.id += f.next; if (i.parent) i.parent += f.next; }
        n.next += f.next;
        f = std::move(n);
        remember(s, f);
        s.me = id; s.version = version; s.state = MG_COLLAB_JOINED;
        s.news.changes.clear(); s.news.fresh = true;
        return;
    }
    if (s.state != MG_COLLAB_JOINED) { stop(s, "The other side said something odd"); return; }
    if (type == 'O') member_change(s, f, p, body);
    else if (type == 'M') {
        const int n = r.number();
        std::vector<Member> all;
        for (int k = 0; k < n && k < COLLAB_MOST; k++) { Member m; m.id = r.number(); m.name = g_member_name(r.text(200)); if (Member* old = member(s, m.id)) { const std::string name = m.name; m = *old; m.name = name; } all.push_back(m); }
        const int most = r.number();
        if (!r.ok || n < 1 || n > COLLAB_MOST) { p.dead = true; return; }
        s.most = std::max(2, std::min(COLLAB_MOST, most));
        for (auto& m : all) if (!member(s, m.id) && !s.members.empty()) tell(s, m.id, m.name + " joined");
        for (auto& m : s.members) { bool stays = false; for (auto& q : all) stays = stays || q.id == m.id; if (!stays) tell(s, m.id, m.name + " left"); }
        s.members = std::move(all);
    } else if (type == 'P') { int id = 0; Presence at; if (!presence_read(body, id, at)) { p.dead = true; return; } if (Member* m = member(s, id)) m->at = at; }
    else if (type == 'L') stop(s, "The host ended it. You keep the form as it is now");
    else if (type != 'p') p.dead = true;
}
void welcome(Session& s, Sock q, const std::string& first = "") { // a stranger, until it shows that it knows the code
    auto p = std::make_unique<Peer>();
    p->s = q; p->nonce = random_bytes(16); p->out = first;
    std::string o;
    put_text(o, PROTOCOL); put_text(o, p->nonce);
    p->send('H', o);
    s.peers.push_back(std::move(p));
}
void relay_frame(Session& s) { // the host at a relay: members call there too, and every one of them gets a connection of its own
    const double t = now();
    if (s.finder) {
        const int what = s.finder->state;
        if (!what) return;
        if (what == 2) { stop(s, "There is no computer called " + s.address); return; }
        s.at.at = s.finder->at; s.at.size = s.finder->size;
        s.finder.reset();
    }
    bool refused = false;
    if (!s.control) {
        if (t < s.retry) return;
        s.control = std::make_unique<Peer>();
        s.control->s = sock_dial((const sockaddr*)&s.at.at, s.at.size, refused);
        s.control->dead = refused;
        s.control->out = std::string(RELAY_HELLO) + "host " + s.room + " " + s.key + "\n";
    }
    Peer& c = *s.control;
    c.pump();
    for (size_t e; (e = c.in.find('\n')) != c.in.npos; c.in.erase(0, e + 1)) {
        const std::string l = c.in.substr(0, e);
        if (l == "ok") { s.reached = true; s.note.clear(); }
        if (l == "full") { stop(s, "The relay is busy. Try again in a minute"); return; }
        if (l.compare(0, 4, "new ") || !s.reached) continue;
        size_t strangers = 0;
        for (auto& p : s.peers) strangers += !p->on;
        const Sock q = strangers < 8 ? sock_dial((const sockaddr*)&s.at.at, s.at.size, refused) : NO_SOCK;
        if (q != NO_SOCK) welcome(s, q, std::string(RELAY_HELLO) + "take " + s.room + " " + s.key + " " + std::to_string(atoi(l.c_str() + 4)) + "\n");
    }
    if (t - s.ping > 20) { s.ping = t; c.out += ".\n"; }
    if (!c.dead && t - c.heard < (s.reached ? 60 : 12)) return;
    if (!s.reached) { stop(s, "No relay answers at " + s.address); return; }
    s.control.reset(); s.retry = t + 3;
    s.note = "The relay does not answer. Nobody new can join until it does";
}
void door_frame(Session& s) {
    const int what = s.door->state;
    if (!s.outside.empty() || !what) return;
    if (what == 1) s.outside = s.door->address + ":" + std::to_string(s.door->port);
    else { s.outside = s.address + ":" + std::to_string(s.port); s.note = s.door->why + ". Only people in your network can join"; }
}
void accept_all(Session& s) {
    for (int k = 0; k < 8; k++) {
        const Sock q = accept(s.ear, nullptr, nullptr);
        if (q == NO_SOCK) return;
        size_t strangers = 0;
        for (auto& p : s.peers) strangers += !p->on;
        if (strangers >= 8) { sock_close(q); continue; }
        sock_set_up(q);
        welcome(s, q);
    }
}
void connect_to(Session& s) {
    const int what = s.finder->state;
    if (what == 0) return;
    const auto at = s.finder;
    s.finder.reset();
    if (what == 2) { stop(s, "There is no computer called " + s.address); return; }
    auto p = std::make_unique<Peer>();
    bool refused = false;
    p->s = sock_dial((const sockaddr*)&at->at, at->size, refused);
    if (p->s == NO_SOCK) { stop(s, "This computer has no network"); return; }
    p->dead = refused;
    if (s.relay) p->out = std::string(RELAY_HELLO) + "member " + s.room + "\n";
    s.peers.push_back(std::move(p));
}
void session_frame(Session& s) {
    if (s.state == MG_COLLAB_OFF) return;
    Form* f = form_get(s.form.c_str());
    if (!f) { stop(s, "The form was closed"); return; }
    const double t = now();
    if (s.state == MG_COLLAB_HOSTING && s.relay) { relay_frame(s); if (s.state == MG_COLLAB_OFF) return; }
    else if (s.finder) connect_to(s);
    if (s.door) door_frame(s);
    if (s.ear != NO_SOCK) accept_all(s);
    for (size_t k = 0; k < s.peers.size(); k++) {
        Peer& p = *s.peers[k];
        p.pump();
        char type = 0; std::string body;
        for (int n = 0; n < 500 && !p.last && p.take(type, body); n++) { // what arrived before it closed still counts
            if (s.state == MG_COLLAB_HOSTING) host_message(s, *f, p, type, body);
            else { member_message(s, *f, p, type, body); if (s.state == MG_COLLAB_OFF) return; }
        }
        if (t - p.heard > (p.on && s.state != MG_COLLAB_CONNECTING ? 60 : 12)) p.dead = true; // a window with an open file dialog says nothing for a while
        if (t - p.said > 2 && p.on) p.send('p', "");
    }
    if (s.state != MG_COLLAB_HOSTING) {
        if (!s.finder && (s.peers.empty() || s.peers[0]->dead)) { stop(s, s.state == MG_COLLAB_CONNECTING ? "Nobody answers there. Is the address right, and does the firewall of the host let MeGUI through?" : "The connection was lost. You keep the form as it is now"); return; }
    } else for (size_t k = 0; k < s.peers.size();) {
        if (!s.peers[k]->dead) { k++; continue; }
        const int id = s.peers[k]->on ? s.peers[k]->id : -1;
        s.peers.erase(s.peers.begin() + (long)k);
        if (id < 0) continue;
        for (size_t q = 0; q < s.members.size(); q++) if (s.members[q].id == id) { tell(s, id, s.members[q].name + " left"); s.members.erase(s.members.begin() + (long)q); break; }
        say_members(s);
    }
    if (s.state != MG_COLLAB_CONNECTING && t - s.synced > .08) { s.synced = t; if (s.state == MG_COLLAB_HOSTING) host_flush(s, *f); else member_flush(s, *f); }
    if (s.state != MG_COLLAB_CONNECTING && t - s.told > .06) {
        const std::string say = presence_text(s.me, s.mine);
        if (say != s.mineSaid) { s.mineSaid = say; s.told = t; everybody(s, 'P', say); }
        if (Member* m = member(s, s.me)) m->at = s.mine;
    }
    for (auto& p : s.peers) p->flush();
}
#endif // __EMSCRIPTEN__

} // namespace

#ifndef __EMSCRIPTEN__
CollabNews collab_news(const std::string& form) { Session* s = find(form); CollabNews n; if (s) std::swap(n, s->news); return n; }
void collab_presence(const std::string& form, const Presence& p) { if (Session* s = find(form)) s->mine = p; }
int collab_state(const std::string& form) { Session* s = find(form); return s ? s->state : MG_COLLAB_OFF; }
int collab_most(const std::string& form) { Session* s = find(form); return s ? s->most : mg_pro() ? COLLAB_MOST : COLLAB_FREE; }
int collab_me(const std::string& form) { Session* s = find(form); return s ? s->me : 0; }
std::vector<Member>& collab_members(const std::string& form) { static std::vector<Member> none; Session* s = find(form); if (s) return s->members; none.clear(); return none; }
void collab_frame() {
    for (auto& s : sessions()) { session_frame(*s.second); if (s.second->state != MG_COLLAB_OFF && g) g->animating = true; } // a program that sleeps while nothing moves would not hear the others
}
void collab_close() {
    std::vector<std::shared_ptr<Door>> doors;
    for (auto& s : sessions()) { if (s.second->door) doors.push_back(s.second->door); everybody(*s.second, 'L', ""); stop(*s.second, ""); }
    sessions().clear();
    for (const double end = now() + 1.5; now() < end; std::this_thread::sleep_for(std::chrono::milliseconds(10))) { bool all = true; for (auto& d : doors) all = all && d->done; if (all) break; } // the port of the router should not stay open
}
#else
CollabNews collab_news(const std::string&) { return {}; }
void collab_presence(const std::string&, const Presence&) {}
int collab_state(const std::string&) { return MG_COLLAB_OFF; }
int collab_most(const std::string&) { return COLLAB_MOST; }
int collab_me(const std::string&) { return 0; }
std::vector<Member>& collab_members(const std::string&) { static std::vector<Member> none; return none; }
void collab_frame() {}
void collab_close() {}
#endif

} // namespace mg

using namespace mg;

#ifndef __EMSCRIPTEN__
static std::string hex_of(const std::string& s) { std::string o; for (unsigned char c : s) { o += "0123456789abcdef"[c >> 4]; o += "0123456789abcdef"[c & 15]; } return o; }
static bool address_read(std::string v, std::string& host, int& port) {
    const size_t colon = v.rfind(':');
    if (colon != v.npos) { port = atoi(v.c_str() + colon + 1); v.resize(colon); }
    for (char c : v) if (!isalnum((unsigned char)c) && c != '.' && c != '-') return false;
    host = v == "localhost" ? "127.0.0.1" : v;
    return !host.empty() && port > 0 && port < 65536;
}
static void look_up(Session& s) {
    s.finder = std::make_shared<Finder>();
    auto look = [](std::shared_ptr<Finder> to, const std::string& where, const std::string& port, int flags) {
        addrinfo want{}, *got = nullptr;
        want.ai_family = AF_INET; want.ai_socktype = SOCK_STREAM; want.ai_flags = flags;
        const bool ok = getaddrinfo(where.c_str(), port.c_str(), &want, &got) == 0 && got && got->ai_addrlen <= sizeof to->at;
        if (ok) { memcpy(&to->at, got->ai_addr, got->ai_addrlen); to->size = (int)got->ai_addrlen; }
        if (got) freeaddrinfo(got);
        return ok;
    };
    if (look(s.finder, s.address, std::to_string(s.port), AI_NUMERICHOST)) s.finder->state = 1;
    else std::thread([look, to = s.finder, host = s.address, port = s.port] { to->state = look(to, host, std::to_string(port), 0) ? 1 : 2; }).detach(); // a name can take seconds
}
static std::unique_ptr<Session> host_new(const char* form, const char* name, unsigned flags) {
    Form* f = form ? form_get(form) : nullptr;
    if (!f) { g_error = "There is no such form"; return nullptr; }
    if (!net_start()) { g_error = "This computer has no network"; return nullptr; }
    mg_collab_leave(form);
    auto s = std::make_unique<Session>();
    s->form = form; s->name = g_member_name(name ? name : "");
    s->most = mg_pro() ? COLLAB_MOST : flags & (MG_COLLAB_UP_TO_3 | MG_COLLAB_INTERNET) ? 3 : COLLAB_FREE;
    for (char c : random_bytes(CODE_LETTERS)) s->code += LETTERS[(unsigned char)c % 32];
    s->state = MG_COLLAB_HOSTING;
    s->doc = doc_of(*f);
    remember(*s, *f);
    Member m;
    m.name = s->name;
    s->members.push_back(m);
    return s;
}
#endif

extern "C" {
#ifndef __EMSCRIPTEN__
int mg_collab_host(const char* form, const char* name, int port, unsigned flags) {
    auto s = host_new(form, name, flags);
    if (!s) return 0;
    if (port < 0 || port > 65535) port = 0;
    const bool any = port == 0, local = collab_local || (flags & MG_COLLAB_THIS_COMPUTER) != 0;
    for (int k = 0; k < (any ? 20 : 1) && s->ear == NO_SOCK; k++) { s->port = any ? 47110 + k : port; s->ear = sock_listen(s->port, local); }
    if (s->ear == NO_SOCK) { g_error = any ? "No free port was found" : "Port " + std::to_string(port) + " is taken"; return 0; }
    s->address = local ? "127.0.0.1" : own_address();
    if (flags & MG_COLLAB_INTERNET && !(flags & MG_COLLAB_THIS_COMPUTER)) {
        s->door = std::make_shared<Door>();
        std::thread(router::run, s->door, collab_router, s->port).detach();
    }
    sessions()[form] = std::move(s);
    return 1;
}
int mg_collab_host_relay(const char* form, const char* name, const char* relay, unsigned flags) {
    std::string host;
    int port = RELAY_PORT;
    if (!address_read(relay ? relay : "", host, port)) { g_error = "A relay looks like relay.example.com or 203.0.113.5:47100"; return 0; }
    auto s = host_new(form, name, flags | MG_COLLAB_INTERNET);
    if (!s) return 0;
    s->relay = true; s->address = host; s->port = port;
    s->room = hex_of(proof(s->code, "relay room").substr(0, 16)); s->key = hex_of(random_bytes(16));
    look_up(*s);
    sessions()[form] = std::move(s);
    return 1;
}
int mg_collab_join(const char* form, const char* invitation, const char* name) {
    if (!form || !invitation) return 0;
    std::string v, host;
    for (const char* p = invitation; *p && v.size() < 400; p++) if ((unsigned char)*p > 32) v += *p;
    const size_t hash = v.rfind('#');
    std::string code = hash == v.npos ? "" : v.substr(hash + 1), at = v.substr(0, hash);
    for (char& c : code) c = (char)toupper((unsigned char)c);
    const bool relay = at.compare(0, 6, "relay@") == 0;
    int port = relay ? RELAY_PORT : 47110;
    if (!address_read(relay ? at.substr(6) : at, host, port) || code.size() != CODE_LETTERS) { g_error = "An invitation looks like 192.168.1.20:47110# and " + std::to_string(CODE_LETTERS) + " letters"; return 0; }
    if (!net_start()) { g_error = "This computer has no network"; return 0; }
    mg_collab_leave(form);
    form_make(form);
    auto s = std::make_unique<Session>();
    s->form = form; s->name = g_member_name(name ? name : ""); s->code = code; s->address = host; s->port = port;
    s->state = MG_COLLAB_CONNECTING; s->me = -1;
    s->relay = relay;
    if (relay) s->room = hex_of(proof(code, "relay room").substr(0, 16));
    look_up(*s);
    sessions()[form] = std::move(s);
    return 1;
}
void mg_collab_leave(const char* form) {
    Session* s = form ? find(form) : nullptr;
    if (!s) return;
    everybody(*s, 'L', "");
    stop(*s, "");
    sessions().erase(form);
}
int mg_collab_state(const char* form) { return form ? collab_state(form) : MG_COLLAB_OFF; }
const char* mg_collab_invitation(const char* form) {
    static std::string o;
    Session* s = form ? find(form) : nullptr;
    const std::string at = !s || s->state != MG_COLLAB_HOSTING ? "" : s->relay ? s->reached ? "relay@" + s->address + ":" + std::to_string(s->port) : "" : s->door ? s->outside : s->address + ":" + std::to_string(s->port);
    o = at.empty() ? "" : at + "#" + s->code;
    return o.c_str();
}
const char* mg_collab_message(const char* form) { static std::string o; Session* s = form ? find(form) : nullptr; o = s ? s->note : ""; return o.c_str(); }
#else
int mg_collab_host(const char*, const char*, int, unsigned) { g_error = "Working together needs the desktop version"; return 0; }
int mg_collab_host_relay(const char*, const char*, const char*, unsigned) { g_error = "Working together needs the desktop version"; return 0; }
int mg_collab_join(const char*, const char*, const char*) { g_error = "Working together needs the desktop version"; return 0; }
void mg_collab_leave(const char*) {}
int mg_collab_state(const char*) { return MG_COLLAB_OFF; }
const char* mg_collab_invitation(const char*) { return ""; }
const char* mg_collab_message(const char*) { return ""; }
#endif
int mg_collab_most(const char* form) { return collab_most(form ? form : ""); }
int mg_collab_count(const char* form) { return form ? (int)collab_members(form).size() : 0; }
const char* mg_collab_member(const char* form, int index) { static std::string o; o.clear(); if (form) { auto& m = collab_members(form); if (index >= 0 && index < (int)m.size()) o = m[(size_t)index].name; } return o.c_str(); }
const char* mg_collab_doing(const char* form, int index) { static std::string o; o.clear(); if (form) { auto& m = collab_members(form); if (index >= 0 && index < (int)m.size()) o = m[(size_t)index].at.doing; } return o.c_str(); }
}
