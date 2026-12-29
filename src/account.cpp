// Accounts in the Hub and the designer. The password is sent once and never kept; what is kept is a token that the server can take back.
#include "account.h"
#include "json.h"
#include "pro.h"
#include <atomic>
#include <future>

namespace mg {
namespace {

struct Kept { std::string id, name; int size = 0; double at = 0; bool hidden = false; int likes = 0, used = 0, reports = 0; std::string badge; };
struct Invite { std::string id, from, badge, title, code; double at = 0; };
struct Person { std::string name, badge; bool blocked = false; int pro = 0, shared = 0; double at = 0; };
struct People {
    bool read = false, off = false, looked = false, owner = false, licensed = false; // off: no files and no network. licensed: the license on this computer came from the account
    std::string token, at, name, recovery, codes, trouble, badge;
    int pro = 0, forms = 0, most = 30, tab = 0, door = 0;
    char user[24] = "", pass[201] = "", other[201] = "", back[40] = "", title[61] = "", code[60] = "", who[24] = "", spare[60] = "", notice[201] = "";
    int much = 0, length = 0, until = 0, part = 0;
    std::vector<Person> people; std::string chosen, looked_for; bool peopled = false; float typed = -1; // the owner's list of accounts
    std::vector<Kept> mine, shared, reported, older; std::string olderOf; // the versions of one form
    std::vector<Invite> invites; std::string joining, inviting; bool peeked = false, peeking = false; // peeked: looked once for invitations, without the dialog
    std::string sums, sure, last; // sure: the form that a second click deletes. last: what was kept at last
    bool listed = false, summed = false;
    std::future<Reply> wait; std::string doing, sent;
};
People& P() { static People* p = new People; return *p; } // never ended, like the marketplace
std::atomic<bool> g_start{false};
std::string file() { return user_file("MeGUI", "account.txt"); }
void keep() {
    People& p = P();
    if (p.off) return;
    form_write(file().c_str(), p.token.empty() ? "" : "account token=" + form_quote(p.token) + " at=" + form_quote(p.at) + " name=" + form_quote(p.name) + (p.licensed ? " licensed=1" : "") + "\n");
}
void load() {
    People& p = P();
    if (p.read) return;
    p.read = true;
    std::string s;
    std::vector<std::pair<std::string, std::string>> w;
    if (p.off || !form_read(file().c_str(), s) || !form_words(s.substr(0, s.find('\n')), w)) return;
    for (auto& q : w) if (q.first == "token") p.token = q.second; else if (q.first == "at") p.at = q.second; else if (q.first == "name") p.name = q.second; else if (q.first == "licensed") p.licensed = true;
    if (p.at.empty()) p.token.clear();
}
void wipe(char* b, size_t n) { volatile char* v = b; while (n--) *v++ = 0; }
void sign_out() { // on this computer
    People& p = P();
    if (p.licensed) mg_pro_forget();
    p.token.clear(); p.name.clear(); p.at.clear(); p.mine.clear(); p.shared.clear(); p.older.clear(); p.olderOf.clear(); p.invites.clear(); p.joining.clear(); p.reported.clear(); p.codes.clear(); p.recovery.clear(); p.sums.clear(); p.last.clear(); p.badge.clear(); p.people.clear(); p.chosen.clear(); p.notice[0] = 0;
    p.owner = p.licensed = p.listed = p.summed = p.peopled = false; p.pro = p.forms = p.tab = 0;
    keep();
}
void ask(const std::string& doing, const char* method, const std::string& path, const std::string& body = "") { // one after the other
    People& p = P();
    if (p.wait.valid() || p.off) return;
    p.doing = doing; p.trouble.clear();
    if (p.token.empty()) p.at = market_address();
    const std::string url = p.at + "/api/" + path, token = p.token, how = method;
    p.wait = std::async(std::launch::async, [url, token, how, body] { return http(how.c_str(), url, body, token); });
}
std::string day_text(int d) { char b[16]; snprintf(b, sizeof b, "%04d-%02d-%02d", d / 10000, d / 100 % 100, d % 100); return b; }
std::string badge_kind(const std::string& s) { return s == "owner" || s == "verified" ? s : ""; }
void about(const Json& j) { // who it is, and the license that belongs to it
    People& p = P();
    if (!j["name"].text().empty()) p.name = j["name"].text().substr(0, 20);
    p.owner = j["owner"].b;
    p.badge = badge_kind(j["badge"].text());
    p.pro = (int)std::max(0., std::min(99991231., j["pro"].n)); // a float has no room for a day
    p.forms = (int)j["forms"].n;
    p.most = std::max(1, (int)j["room"]["forms"].n);
    const std::string l = j["license"].text();
    if (!l.empty()) { if (mg_pro_unlock(l.c_str())) { p.licensed = true; if (!p.off) mg_pro_keep(); } }
    else if (p.licensed) { p.licensed = false; mg_pro_forget(); }
    keep();
}
std::vector<Kept> list(const Json& j) {
    std::vector<Kept> o;
    for (auto& f : j.a) { Kept k; k.id = f["id"].text(); k.name = f["name"].text().substr(0, 80); k.size = (int)f["size"].n; k.at = f["at"].n; k.hidden = f["hidden"].b; k.likes = (int)f["likes"].n; k.used = (int)f["downloads"].n; k.reports = (int)f["reports"].n; k.badge = badge_kind(f["badge"].text()); if (k.id.size() == 16 && k.id.find_first_not_of("0123456789abcdef") == k.id.npos && o.size() < 500) o.push_back(k); }
    return o;
}
bool plain_id(const std::string& s) { if (s.size() != 16) return false; for (char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false; return true; } // it becomes part of an address
std::vector<Invite> invited(const Json& j) {
    std::vector<Invite> o;
    for (auto& f : j.a) {
        Invite k; k.id = f["id"].text(); k.from = f["from"].text().substr(0, 20); k.badge = badge_kind(f["badge"].text()); k.title = f["title"].text().substr(0, 80); k.code = f["code"].text(); k.at = f["at"].n;
        if (plain_id(k.id) && !k.from.empty() && k.code.size() >= 10 && k.code.size() <= 200 && o.size() < 50) o.push_back(std::move(k));
    }
    return o;
}
std::string pair_json(std::initializer_list<std::pair<const char*, std::string>> l) { std::string o = "{"; for (auto& q : l) o += (o.size() > 1 ? "," : "") + json_str(q.first) + ":" + json_str(q.second); return o + "}"; }
std::string ago(double at) {
    const double s = (double)time(nullptr) - at / 1000;
    if (s < 90) return "just now";
    if (s < 5400) return std::to_string((int)(s / 60)) + " minutes ago";
    if (s < 129600) return std::to_string((int)(s / 3600 + .5)) + " hours ago";
    return std::to_string((int)(s / 86400 + .5)) + " days ago";
}
std::string size_text(int n) { return n < 1024 ? std::to_string(n) + " B" : std::to_string((n + 512) / 1024) + " KB"; }
void door() { // nobody is signed in
    People& p = P();
    const char* const DOORS[] = {"Sign in", "New account", "Forgot password"};
    const int was = p.door;
    mg_segmented("##door", DOORS, 3, &p.door);
    if (was != p.door) { p.trouble.clear(); wipe(p.pass, sizeof p.pass); }
    if (p.door == 1) mg_text_muted("With an account your forms are on every computer, what you share carries your name, and Pro comes by itself. It needs no email address.");
    mg_input_text("Name", p.user, sizeof p.user, p.door == 1 ? "3 to 20 letters and digits. Everybody can see it" : "", 0);
    if (p.door == 2) mg_input_text("Recovery code", p.back, sizeof p.back, "You got it when you made the account", 0);
    g->entered = false;
    if (p.door) mg_password(p.door == 2 ? "New password" : "Password", p.pass, sizeof p.pass, "10 characters or more"); else mg_input_text("Password", p.pass, sizeof p.pass, "", MG_TEXT_PASSWORD);
    const bool enter = g->entered, busy = p.wait.valid();
    if (!p.trouble.empty()) mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr);
    mg_disabled_begin(busy || strlen(p.user) < 3 || !*p.pass || (p.door == 2 && !*p.back));
    const char* const GO[] = {"Sign in", "Make my account", "Set the new password"};
    if (mg_button_ex((std::string(busy ? "One moment..." : GO[p.door]) + "##go").c_str(), "log-in", MG_BUTTON_ACCENT) || (enter && !busy && strlen(p.user) >= 3 && *p.pass && (p.door != 2 || *p.back))) {
        if (p.door == 0) ask("in", "POST", "session", pair_json({{"name", p.user}, {"password", p.pass}}));
        else if (p.door == 1) ask("new", "POST", "account", pair_json({{"name", p.user}, {"password", p.pass}}));
        else ask("in again", "POST", "recover", pair_json({{"name", p.user}, {"recovery", p.back}, {"password", p.pass}}));
        wipe(p.pass, sizeof p.pass);
    }
    mg_disabled_end();
}
void recovery() {
    People& p = P();
    mg_alert("Write this down now", "It is the only way back when you forget your password. Nobody can see it again, not even we.", MG_WARNING, nullptr);
    const Rect r = alloc(0, 62);
    panel(r, M(MG_METRIC_CARD_RADIUS), T(MG_COL_FIELD), T(MG_COL_ACCENT));
    text_center(r, fsz() + 4, 1, T(MG_COL_TEXT), p.recovery.c_str());
    mg_row_begin(2);
    if (mg_button_ex("Copy##recovery", "copy", 0)) { clipboard_set(p.recovery); mg_notify(MG_SUCCESS, "Copied", "Put it somewhere safe.", 3); }
    if (mg_button_ex("I have kept it", "check", MG_BUTTON_ACCENT)) p.recovery.clear();
    mg_row_end();
}
// A line of a list: true when it was clicked. Its buttons come after it, from the right.
bool entry(const Kept& k, const std::string& detail, float buttons, Rect& r) {
    r = alloc(0, 46);
    const u64 id = hash_id(("entry" + k.id).c_str());
    const Rect mine{r.x, r.y, r.w - buttons, r.h};
    const Hit h = buttons < r.w ? hit(id, mine) : Hit();
    const float v = anim(id, 0, h.hover ? 1.f : 0.f, 20);
    panel(r, M(MG_METRIC_FIELD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .2f), v), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), v));
    text_fit(r.x + 14, r.y + 16, r.w - buttons - 24, fsz(), 1, T(MG_COL_TEXT), k.name.c_str());
    text_fit(r.x + 14, r.y + 32, r.w - buttons - 24, fsz() - 2, 0, T(MG_COL_TEXT_DIM), detail.c_str());
    focus_ring(h, mine, M(MG_METRIC_FIELD_RADIUS));
    return h.click;
}
bool side(const Rect& r, float from, float w, const char* label, const char* ic, int style = MG_BUTTON_GHOST) { lay_push(Flow::V, {r.r() - from, r.y + 6, w, 34}, 0); const bool c = mg_button_ex(label, ic, style) != 0; lay_pop(); return c; }
void invitations() { // people who want to work together
    People& p = P();
    for (size_t n = 0; n < p.invites.size(); n++) {
        const Invite k = p.invites[n];
        Kept line; line.id = k.id; line.name = k.from + " invites you" + (k.title.empty() ? "" : " to " + k.title);
        Rect r;
        id_push(k.id.c_str());
        entry(line, "To work on it together, " + ago(k.at), 214, r);
        const bool yes = side(r, 208, 96, "Join", "log-in", MG_BUTTON_ACCENT), no = side(r, 106, 100, "No", "x");
        id_pop();
        if ((yes || no) && !p.wait.valid()) { if (yes) p.joining = k.code; p.invites.erase(p.invites.begin() + (long)n); ask("answered", "DELETE", "invites/" + k.id); return; }
    }
}
void forms(const std::string& now, const std::string& title) {
    People& p = P();
    invitations();
    if (!*p.title) snprintf(p.title, sizeof p.title, "%s", title.c_str());
    mg_row_begin(2);
    mg_input_text("##kept name", p.title, sizeof p.title, "Name of this form", 0);
    bool there = false;
    for (auto& k : p.mine) there = there || k.name == p.title;
    mg_disabled_begin(p.wait.valid() || !*p.title);
    if (mg_button_ex(p.doing == "keep" && p.wait.valid() ? "Saving...##keep" : there ? "Save over the old one##keep" : "Save this form##keep", "cloud-up", MG_BUTTON_ACCENT)) { p.sent = now; ask("keep", "POST", "mine", pair_json({{"name", p.title}, {"text", now}})); }
    mg_disabled_end();
    mg_row_end();
    if (p.mine.empty()) mg_empty(p.listed ? "cloud" : "hourglass", p.listed ? "No forms here yet" : "One moment", p.listed ? "Save the one you work on, and open it on any computer. Only you can see it." : "", 0);
    else {
        mg_scroll_begin("##kept", std::min(320.f, 54.f * (float)(p.mine.size() + (p.olderOf.empty() ? 0 : std::max<size_t>(1, p.older.size())))));
        for (auto& k : p.mine) {
            Rect r;
            id_push(k.id.c_str());
            const bool open = p.olderOf == k.id;
            if (entry(k, size_text(k.size) + ", " + ago(k.at), 236, r)) ask("open", "GET", "mine/" + k.id);
            if (side(r, 230, 110, open ? "Close" : "Earlier", open ? "chevron-up" : "history")) { p.older.clear(); if (open) p.olderOf.clear(); else { p.olderOf = k.id; ask("older", "GET", "versions/" + k.id); } }
            const bool sure = p.sure == k.id;
            if (side(r, 116, 110, sure ? "Really?" : "Delete", "trash", sure ? MG_BUTTON_DANGER : MG_BUTTON_GHOST)) { if (sure) { ask("drop", "DELETE", "mine/" + k.id); p.sure.clear(); } else p.sure = k.id; }
            if (open) {
                if (p.older.empty()) mg_text_muted(p.wait.valid() ? "One moment" : "Nothing yet. Whenever you save over a form, the one before is kept here, up to ten.");
                for (auto& v : p.older) { Rect q; id_push(v.id.c_str()); if (entry(v, size_text(v.size) + ". Opens as a copy, and changes nothing until you save", 0, q)) ask("open", "GET", "version/" + v.id); id_pop(); }
            }
            id_pop();
        }
        mg_scroll_end();
    }
    mg_text_muted((std::to_string(p.mine.size()) + " of " + std::to_string(p.most) + " forms").c_str());
}
void shared() {
    People& p = P();
    if (p.shared.empty()) { mg_empty("upload", "You have not shared anything", "What you put into the marketplace while you are signed in is listed here.", 0); }
    else {
        mg_scroll_begin("##shared", std::min(320.f, 54.f * (float)p.shared.size()));
        for (auto& k : p.shared) {
            Rect r;
            id_push(k.id.c_str());
            entry(k, std::to_string(k.likes) + " likes, used " + std::to_string(k.used) + " times" + (k.hidden ? ", hidden because people reported it" : ""), 132, r);
            const bool sure = p.sure == k.id;
            if (side(r, 126, 120, sure ? "Really?" : "Take it out", "trash", sure ? MG_BUTTON_DANGER : MG_BUTTON_GHOST)) { if (sure) { ask("drop shared", "DELETE", "forms/" + k.id); p.sure.clear(); } else p.sure = k.id; }
            id_pop();
        }
        mg_scroll_end();
    }
    if (mg_button_ex("Share this form", "store", 0)) { mg_popup_close(); market_open(true); }
}
void pro() {
    People& p = P();
    const Rect b = alloc(0, 84);
    effect(p.pro ? "aurora" : "silk", b, M(MG_METRIC_CARD_RADIUS), 1);
    text(b.x + 20, b.y + 32, 22, 1, {1, 1, 1, 1}, p.pro ? "Pro is on" : MG_PRO_PRICE);
    text(b.x + 20, b.y + 58, fsz(), 0, {1, 1, 1, .88f}, p.pro >= 99991231 ? "It never ends" : p.pro ? ("Until " + day_text(p.pro)).c_str() : "5 people in one form, more icons and sounds, 500 forms online");
    if (*MG_PRO_SHOP && mg_button_ex(p.pro ? "Another month" : "Get MeGUI Pro", "star", MG_BUTTON_ACCENT)) mg_open_link(MG_PRO_SHOP);
    mg_input_text("A code for Pro", p.code, sizeof p.code, "MEPRO-XXXXX-XXXXX-XXXXX-XXXXX", 0);
    if (!p.trouble.empty()) mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr);
    mg_disabled_begin(p.wait.valid() || strlen(p.code) < 20);
    if (mg_button_ex("Use this code", "check", *MG_PRO_SHOP ? 0 : MG_BUTTON_ACCENT)) ask("code", "POST", "pro", pair_json({{"code", p.code}}));
    mg_disabled_end();
    mg_text_muted("It counts from today, or from the day your Pro would end. It works on every computer where you sign in, also without the internet for up to 40 days.");
}
void settings() {
    People& p = P();
    if (!p.trouble.empty()) mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr);
    mg_input_text("Your password now", p.other, sizeof p.other, "", MG_TEXT_PASSWORD);
    mg_password("New password", p.pass, sizeof p.pass, "10 characters or more");
    mg_disabled_begin(p.wait.valid() || !*p.other || !*p.pass);
    if (mg_button_ex("Change the password", "key", 0)) { ask("password", "POST", "account/password", pair_json({{"old", p.other}, {"password", p.pass}})); wipe(p.pass, sizeof p.pass); wipe(p.other, sizeof p.other); }
    mg_disabled_end();
    mg_separator();
    mg_disabled_begin(p.wait.valid());
    if (mg_button_ex("Sign out on this computer", "log-out", 0)) ask("out", "DELETE", "session");
    mg_disabled_end();
    mg_text_muted("To delete the account, type your password above and hold the button. Your forms online and everything you shared go with it.");
    mg_disabled_begin(p.wait.valid() || !*p.other);
    if (mg_hold("Delete my account", "trash", 2, 0)) { ask("gone", "POST", "account/delete", pair_json({{"old", p.other}})); wipe(p.other, sizeof p.other); }
    mg_disabled_end();
}
void owner_people() {
    People& p = P();
    char before[24];
    memcpy(before, p.who, sizeof before);
    mg_search("##who", p.who, sizeof p.who, "Name of an account");
    if (strcmp(before, p.who)) p.typed = g->time;
    if (p.typed >= 0 && (g->time - p.typed > .4f || g->time < p.typed)) { p.typed = -1; p.peopled = false; }
    if (!p.peopled && !p.wait.valid()) {
        p.peopled = true; p.looked_for.clear();
        for (const char* c = p.who; *c; c++) if (isalnum((unsigned char)*c) || *c == '.' || *c == '_' || *c == '-') p.looked_for += *c;
        ask("people", "GET", "owner/people?q=" + p.looked_for);
    }
    if (p.people.empty()) { mg_empty(p.wait.valid() ? "hourglass" : "users", p.wait.valid() ? "One moment" : "Nobody found", "", 0); return; }
    for (auto& k : p.people) {
        id_push(k.name.c_str());
        const bool open = p.chosen == k.name;
        const Rect r = alloc(0, 46);
        const u64 id = hash_id("person");
        const Hit h = hit(id, r);
        const float v = anim(id, 0, h.hover || open ? 1.f : 0.f, 20);
        panel(r, M(MG_METRIC_FIELD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .2f), v), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), v));
        face(k.name, r.x + 25, r.cy(), 28, 0);
        const float w = text_fit(r.x + 48, r.y + 16, r.w - 110, fsz(), 1, T(MG_COL_TEXT), k.name.c_str());
        badge(k.badge, r.x + 53 + w, r.y + 16, 15);
        std::string detail = "Made " + ago(k.at) + ", " + std::to_string(k.shared) + (k.shared == 1 ? " form shared" : " forms shared");
        if (k.pro) detail += k.pro >= 99991231 ? ", Pro for ever" : ", Pro until " + day_text(k.pro);
        text_fit(r.x + 48, r.y + 32, r.w - 150, fsz() - 2, 0, T(MG_COL_TEXT_DIM), detail.c_str());
        if (k.blocked) { const char* const B = "Blocked"; pill(r.r() - pill_w(B) - 38, r.cy(), B, MG_ERROR); }
        icon(open ? "chevron-up" : "chevron-down", r.r() - 18, r.cy(), 14, T(MG_COL_TEXT_DIM));
        focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
        if (h.click) { p.chosen = open ? "" : k.name; p.sure.clear(); }
        if (open && k.badge == "owner") mg_text_muted("This is an owner: always with a badge and Pro, and nobody can block them.");
        else if (open) {
            const std::string who = json_str(k.name);
            mg_disabled_begin(p.wait.valid());
            mg_row_begin(2);
            const bool has = k.badge == "verified", sure = p.sure == k.name;
            if (mg_button_ex(has ? "Take the badge back" : "Give the verified badge", has ? "x" : "check", has ? 0 : MG_BUTTON_ACCENT)) ask("person", "POST", "owner/badge", "{\"name\":" + who + ",\"on\":" + (has ? "false}" : "true}"));
            if (mg_button_ex(k.blocked ? "Let them share again" : sure ? "Really block?" : "Block from sharing", k.blocked ? "check" : "eye-off", k.blocked || !sure ? 0 : MG_BUTTON_DANGER)) {
                if (k.blocked || sure) { ask("person", "POST", "owner/block", "{\"name\":" + who + ",\"on\":" + (k.blocked ? "false}" : "true}")); p.sure.clear(); } else p.sure = k.name;
            }
            mg_row_end();
            mg_row_begin(2);
            const char* const UNTIL[] = {"Pro for a month", "Pro for a year", "Pro for ever", "End Pro"};
            mg_combo("##until", &p.until, UNTIL, 4);
            if (mg_button_ex("Do it", "star", 0)) {
                std::string until = p.until == 2 ? "ever" : "";
                if (p.until < 2) { const time_t t = time(nullptr) + (p.until ? 365 : 31) * 86400; tm n{};
#ifdef _WIN32
                    gmtime_s(&n, &t);
#else
                    gmtime_r(&t, &n);
#endif
                    until = day_text((n.tm_year + 1900) * 10000 + (n.tm_mon + 1) * 100 + n.tm_mday); }
                ask("person", "POST", "owner/pro", pair_json({{"name", k.name}, {"until", until}}));
            }
            mg_row_end();
            mg_disabled_end();
        }
        id_pop();
    }
}
void owner_codes() {
    People& p = P();
    const char* const LONG[] = {"1 month", "3 months", "1 year", "For ever"}; const int MONTHS[] = {1, 3, 12, 0};
    const char* const MANY[] = {"1 code", "5 codes", "20 codes", "50 codes"}; const int COUNT[] = {1, 5, 20, 50};
    mg_text_muted("One for each buyer. They type it under Account, Pro. You see them only now, so copy them.");
    mg_row_begin(3);
    mg_combo("##many", &p.much, MANY, 4);
    mg_combo("##long", &p.length, LONG, 4);
    mg_disabled_begin(p.wait.valid());
    if (mg_button_ex("Make them", "key", MG_BUTTON_ACCENT)) ask("codes", "POST", "owner/codes", "{\"count\":" + std::to_string(COUNT[p.much]) + ",\"months\":" + std::to_string(MONTHS[p.length]) + "}");
    mg_disabled_end();
    mg_row_end();
    if (!p.codes.empty()) {
        std::vector<char> b(p.codes.begin(), p.codes.end());
        b.push_back(0); b.push_back(0);
        mg_text_area("codes", b.data(), (int)b.size(), 96, MG_TEXT_READ_ONLY | MG_TEXT_CODE);
        if (mg_button_ex("Copy##codes", "copy", 0)) { clipboard_set(p.codes); mg_notify(MG_SUCCESS, "Copied", "", 2); }
    }
    mg_separator();
    mg_text_muted("A code that went to the wrong place can be withdrawn, as long as nobody has used it.");
    mg_row_begin(2);
    mg_input_text("##spare", p.spare, sizeof p.spare, "MEPRO-XXXXX-XXXXX-XXXXX-XXXXX", 0);
    mg_disabled_begin(p.wait.valid() || strlen(p.spare) < 20);
    if (mg_button_ex("Withdraw it", "x", 0)) ask("withdraw", "POST", "owner/withdraw", pair_json({{"code", p.spare}}));
    mg_disabled_end();
    mg_row_end();
}
void owner_forms() {
    People& p = P();
    if (p.reported.empty()) mg_empty("check", "Nothing was reported", "Forms that people report come here. In the marketplace you can also hide any form with its flag, and put it first with its star.", 0);
    for (auto& k : p.reported) {
        Rect r;
        id_push(k.id.c_str());
        entry(k, std::to_string(k.reports) + (k.reports == 1 ? " report" : " reports") + (k.badge.empty() ? "" : ", by somebody with a badge") + (k.hidden ? ", hidden" : ""), 226, r);
        if (side(r, 220, 104, k.hidden ? "Show" : "Hide", k.hidden ? "eye" : "eye-off")) ask("report", "POST", "forms/" + k.id + "/report", "{}");
        const bool sure = p.sure == k.id;
        if (side(r, 110, 104, sure ? "Really?" : "Delete", "trash", sure ? MG_BUTTON_DANGER : MG_BUTTON_GHOST)) { if (sure) { ask("report", "DELETE", "forms/" + k.id); p.sure.clear(); } else p.sure = k.id; }
        id_pop();
    }
}
void owner_notice() {
    People& p = P();
    mg_text_muted("Everybody reads this above the marketplace, in the Hub and in the browser. Leave it empty to take it away.");
    mg_input_text("##notice", p.notice, sizeof p.notice, "For example: the contest ends on Sunday", 0);
    mg_disabled_begin(p.wait.valid());
    if (mg_button_ex(*p.notice ? "Show it" : "Take it away", "bell", MG_BUTTON_ACCENT)) ask("notice", "POST", "owner/notice", pair_json({{"text", p.notice}}));
    mg_disabled_end();
}
void owner() {
    People& p = P();
    if (!p.summed && !p.wait.valid()) { p.summed = true; ask("sums", "GET", "owner/all"); }
    if (!p.trouble.empty()) mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr);
    const char* const PARTS[] = {"People", "Codes", "Forms", "Message", "Numbers"};
    const int was = p.part;
    mg_segmented("##owner part", PARTS, 5, &p.part);
    if (was != p.part) { p.trouble.clear(); p.sure.clear(); p.summed = p.peopled = false; }
    mg_scroll_begin("##owner", 400);
    if (p.part == 0) owner_people(); else if (p.part == 1) owner_codes(); else if (p.part == 2) owner_forms(); else if (p.part == 3) owner_notice(); else mg_text(p.sums.c_str());
    mg_scroll_end();
}
} // namespace

const std::string& account_badge() { return P().badge; }
float badge(const std::string& kind, float x, float cy, float size) {
    if (kind.empty()) return 0;
    const bool boss = kind == "owner";
    const Rect r{x, cy - size * .5f, size, size};
    const Col a = boss ? Col{.93f, .66f, .14f, 1} : Col{.23f, .56f, .98f, 1}, b = boss ? Col{.76f, .46f, .04f, 1} : Col{.12f, .40f, .90f, 1};
    figure(r, 9, .8f, a, b, 0, .5f, 0, a);
    icon("check", r.cx(), r.cy(), size * .62f, {1, 1, 1, 1});
    if (mouse_in(r)) mg_tooltip(boss ? "The owner of this marketplace" : "Verified by the owner of this marketplace");
    return size;
}
void account_card() {
    People& p = P();
    const Rect r = alloc(0, 44);
    face(p.name, r.x + 22, r.cy(), 38, mg_pro() ? 1 : 0);
    const float w = text_fit(r.x + 52, r.y + 14, r.w - 90, fsz() + 2, 1, T(MG_COL_TEXT), p.name.c_str());
    badge(p.badge, r.x + 58 + w, r.y + 14, 18);
    const std::string pro = !p.pro ? "Free" : p.pro >= 99991231 ? "Pro, for ever" : "Pro until " + day_text(p.pro);
    text_fit(r.x + 52, r.y + 32, r.w - 60, fsz() - 1, 0, T(MG_COL_TEXT_DIM), (p.badge == "owner" ? "Owner, " + pro : p.badge == "verified" ? "Verified, " + pro : pro).c_str());
}

bool account_answer(const std::string& doing, const Reply& r) {
    People& p = P();
    Json j;
    const bool ok = (r.status == 200 || r.status == 201) && json_read(r.body, j);
    if (!ok) {
        if (r.status == 401 && doing != "in" && doing != "new" && doing != "in again") { sign_out(); p.trouble = "You were signed out. Sign in again"; return false; }
        if (doing != "start") p.trouble = market_says(r); // no internet at the start: nothing to say
        return false;
    }
    if (doing == "in" || doing == "new" || doing == "in again") {
        if (j["token"].text().size() < 20) { p.trouble = "There is no account server at this address"; return false; }
        p.token = j["token"].text(); p.recovery = j["recovery"].text(); p.tab = p.door = 0; p.listed = p.summed = p.peopled = false;
        wipe(p.back, sizeof p.back);
        about(j);
    } else if (doing == "start" || doing == "code") {
        about(j);
        if (doing == "code") { p.code[0] = 0; mg_notify(MG_SUCCESS, "Pro is on", "Thank you!", 4); mg_burst("confetti", g->mx, g->my); }
    } else if (doing == "list") { p.mine = list(j["forms"]); p.shared = list(j["shared"]); p.invites = invited(j["invites"]); p.listed = true; if (p.peeking) for (auto& k : p.invites) mg_notify(MG_INFO, (k.from + " invites you").c_str(), "To work on a form together. It is in your account.", 6); p.peeking = false; }
    else if (doing == "older") { p.older = list(j["versions"]); for (auto& k : p.older) k.name = "From " + ago(k.at); }
    else if (doing == "invite") mg_notify(MG_SUCCESS, "Invited", (j["name"].text().substr(0, 20) + " finds it in the account.").c_str(), 4);
    else if (doing == "keep") { p.listed = false; p.last = p.sent; mg_notify(MG_SUCCESS, "Saved in your account", "Open it on any computer where you sign in.", 4); }
    else if (doing == "drop" || doing == "drop shared") p.listed = false;
    else if (doing == "password") mg_notify(MG_SUCCESS, "The password is changed", "Everywhere else you are signed out now.", 5);
    else if (doing == "out" || doing == "gone") sign_out();
    else if (doing == "codes") { p.codes.clear(); for (auto& c : j["codes"].a) p.codes += (p.codes.empty() ? "" : "\n") + c.text(); p.summed = false; }
    else if (doing == "person") { mg_notify(MG_SUCCESS, "Done", (j["name"].text().substr(0, 20) + " sees it at the next start.").c_str(), 4); p.peopled = p.summed = false; }
    else if (doing == "people") {
        p.people.clear();
        for (auto& f : j["people"].a) { Person k; k.name = f["name"].text().substr(0, 20); k.badge = badge_kind(f["badge"].text()); k.blocked = f["blocked"].b; k.pro = (int)std::max(0., std::min(99991231., f["pro"].n)); k.shared = (int)f["shared"].n; k.at = f["at"].n; if (!k.name.empty() && p.people.size() < 50) p.people.push_back(k); }
    } else if (doing == "withdraw") { p.spare[0] = 0; p.summed = false; mg_notify(MG_SUCCESS, "Withdrawn", "This code gives nothing any more.", 4); }
    else if (doing == "notice") mg_notify(MG_SUCCESS, *p.notice ? "Everybody sees it now" : "It is gone", "", 4);
    else if (doing == "report") p.summed = false;
    else if (doing == "sums") {
        auto n = [&](const char* k) { return json_num(j[k].n); };
        auto of = [&](const char* k, const char* one, const char* more) { return n(k) + (j[k].n == 1 ? one : more); };
        p.sums = of("accounts", " account", " accounts") + ", " + n("week") + " new this week\n" + n("pro") + " with Pro, " + n("verified") + " verified, " + n("blocked") + " blocked\n" + of("codes", " code", " codes") + " not used yet\n" + of("forms", " form", " forms") + " in the marketplace, used " + of("downloads", " time", " times") + ", " + of("likes", " like", " likes") + "\n" + of("kept", " form", " forms") + " in accounts, " + size_text((int)std::min(2e9, j["bytes"].n));
        snprintf(p.notice, sizeof p.notice, "%s", j["notice"].text().c_str());
        p.reported = list(j["reported"]);
    }
    return true;
}
void account_start() { g_start = true; }
void account_open(int tab) { load(); P().tab = tab; P().listed = P().summed = P().peopled = false; P().trouble.clear(); mg_modal_open("designer account"); }
bool account_on() { load(); return !P().token.empty(); }
std::string account_name() { return P().name; }
std::string account_token(const std::string& address) { load(); return address == P().at ? P().token : ""; }
bool account_owner(const std::string& address) { return P().owner && !account_token(address).empty(); }
bool account_kept(const std::string& mine) { return account_on() && !P().last.empty() && P().last == mine; }
void account_invite(const std::string& who, const std::string& invitation, const std::string& title) { if (account_on()) ask("invite", "POST", "invites", pair_json({{"name", who}, {"code", invitation}, {"title", title}})); }
std::string account_joining() { std::string s; s.swap(P().joining); return s; }
void account_forget() { People& p = P(); if (p.wait.valid()) p.wait.wait(); p = People(); p.read = p.off = true; g_start = false; }

bool account_dialog(const std::string& mine, const std::string& title, std::string& chosen) {
    People& p = P();
    if (g_start && !p.looked) { p.looked = true; load(); if (!p.token.empty()) ask("start", "GET", "account"); }
    bool use = false;
    if (p.wait.valid() && p.wait.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        const Reply r = p.wait.get();
        const std::string doing = p.doing;
        const bool well = account_answer(doing, r);
        if (!well && doing == "invite") { mg_notify(MG_ERROR, "Not invited", P().trouble.c_str(), 6); P().trouble.clear(); }
        if (!well && doing == "older") p.olderOf.clear();
        if (well && doing == "open") {
            Json j; Form f; Project q; std::string err;
            json_read(r.body, j);
            chosen = j["text"].text();
            use = is_project(chosen) ? project_parse(q, chosen, err) : form_parse(f, chosen.c_str(), err);
            if (use) { p.last = chosen; snprintf(p.title, sizeof p.title, "%s", j["name"].text().c_str()); } else p.trouble = "This form cannot be opened: " + err;
        }
    }
    if (p.looked && !p.peeked && !p.wait.valid()) { p.peeked = true; if (!p.token.empty() && !p.listed) { p.peeking = true; ask("list", "GET", "mine"); } } // did somebody invite this person?
    if (p.wait.valid()) g->animating = true;
    if (!mg_modal_begin("designer account", "Your MeGUI account", 600)) { p.sure.clear(); p.codes.clear(); return use; }
    load();
    if (market_address().empty()) mg_empty("cloud-off", "No server", "Accounts are on the server of the marketplace. Type its address under Market, Address.", 0);
    else if (p.token.empty()) door();
    else if (!p.recovery.empty()) recovery();
    else {
        account_card();
        const char* const TABS[] = {"My forms", "Shared", "Pro", "Account", "Owner"};
        const int was = p.tab;
        p.tab = std::min(p.tab, p.owner ? 4 : 3);
        mg_tabs("account", TABS, p.owner ? 5 : 4, &p.tab);
        if (was != p.tab) { p.trouble.clear(); p.sure.clear(); }
        if (!p.listed && p.tab <= ACCOUNT_SHARED && !p.wait.valid()) { if (p.trouble.empty()) ask("list", "GET", "mine"); }
        if (p.tab <= ACCOUNT_SHARED && !p.trouble.empty()) { mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr); if (mg_button_ex("Try again##account", "refresh", 0)) p.trouble.clear(); }
        if (p.tab == ACCOUNT_FORMS) forms(mine, title);
        else if (p.tab == ACCOUNT_SHARED) shared();
        else if (p.tab == ACCOUNT_PRO) pro();
        else if (p.tab == ACCOUNT_SETTINGS) settings();
        else owner();
    }
    if (use || !p.joining.empty()) mg_popup_close();
    mg_modal_end();
    return use;
}

} // namespace mg
