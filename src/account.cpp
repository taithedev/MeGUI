// Accounts in the Creator and the designer. The password is sent once and never kept; what is kept is a token that the server can take back.
#include "account.h"
#include "json.h"
#include "pro.h"
#include <atomic>
#include <future>

namespace mg {
namespace {

struct Kept { std::string id, name; int size = 0; double at = 0; bool hidden = false; int likes = 0, used = 0, reports = 0; };
struct People {
    bool read = false, off = false, looked = false, owner = false, licensed = false; // off: no files and no network. licensed: the license on this computer came from the account
    std::string token, at, name, recovery, codes, trouble;
    int pro = 0, forms = 0, most = 30, tab = 0, door = 0;
    char user[24] = "", pass[201] = "", other[201] = "", back[40] = "", title[61] = "", code[60] = "", who[24] = "";
    int much = 0, length = 0, until = 0;
    std::vector<Kept> mine, shared, reported;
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
    p.token.clear(); p.name.clear(); p.at.clear(); p.mine.clear(); p.shared.clear(); p.reported.clear(); p.codes.clear(); p.recovery.clear(); p.sums.clear(); p.last.clear();
    p.owner = p.licensed = p.listed = p.summed = false; p.pro = p.forms = p.tab = 0;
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
void about(const Json& j) { // who it is, and the license that belongs to it
    People& p = P();
    if (!j["name"].text().empty()) p.name = j["name"].text().substr(0, 20);
    p.owner = j["owner"].b;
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
    for (auto& f : j.a) { Kept k; k.id = f["id"].text(); k.name = f["name"].text().substr(0, 80); k.size = (int)f["size"].n; k.at = f["at"].n; k.hidden = f["hidden"].b; k.likes = (int)f["likes"].n; k.used = (int)f["downloads"].n; k.reports = (int)f["reports"].n; if (k.id.size() == 16 && k.id.find_first_not_of("0123456789abcdef") == k.id.npos && o.size() < 500) o.push_back(k); }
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
void forms(const std::string& now, const std::string& title) {
    People& p = P();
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
        mg_scroll_begin("##kept", std::min(300.f, 54.f * (float)p.mine.size()));
        for (auto& k : p.mine) {
            Rect r;
            id_push(k.id.c_str());
            if (entry(k, size_text(k.size) + ", " + ago(k.at), 122, r)) ask("open", "GET", "mine/" + k.id);
            const bool sure = p.sure == k.id;
            if (side(r, 116, 110, sure ? "Really?" : "Delete", "trash", sure ? MG_BUTTON_DANGER : MG_BUTTON_GHOST)) { if (sure) { ask("drop", "DELETE", "mine/" + k.id); p.sure.clear(); } else p.sure = k.id; }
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
void owner() {
    People& p = P();
    if (!p.summed) { p.summed = true; ask("sums", "GET", "owner/all"); }
    if (!p.trouble.empty()) mg_alert("That did not work", p.trouble.c_str(), MG_ERROR, nullptr);
    mg_text_muted(p.sums.c_str());
    mg_scroll_begin("##owner", 400);
    const char* const LONG[] = {"1 month", "3 months", "1 year", "For ever"}; const int MONTHS[] = {1, 3, 12, 0};
    const char* const MANY[] = {"1 code", "5 codes", "20 codes", "50 codes"}; const int COUNT[] = {1, 5, 20, 50};
    mg_heading("Codes for Pro");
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
    mg_heading("Give Pro to an account");
    mg_row_begin(3);
    mg_input_text("##who", p.who, sizeof p.who, "Name of the account", 0);
    const char* const UNTIL[] = {"For a month", "For a year", "For ever", "End it"};
    mg_combo("##until", &p.until, UNTIL, 4);
    mg_disabled_begin(p.wait.valid() || strlen(p.who) < 3);
    if (mg_button_ex("Do it", "check", 0)) {
        std::string until = p.until == 2 ? "ever" : "";
        if (p.until < 2) { const time_t t = time(nullptr) + (p.until ? 365 : 31) * 86400; tm n{};
#ifdef _WIN32
            gmtime_s(&n, &t);
#else
            gmtime_r(&t, &n);
#endif
            until = day_text((n.tm_year + 1900) * 10000 + (n.tm_mon + 1) * 100 + n.tm_mday); }
        ask("give", "POST", "owner/pro", pair_json({{"name", p.who}, {"until", until}}));
    }
    mg_disabled_end();
    mg_row_end();
    mg_heading("Reported forms");
    if (p.reported.empty()) mg_text_muted("None.");
    for (auto& k : p.reported) {
        Rect r;
        id_push(k.id.c_str());
        entry(k, std::to_string(k.reports) + " reports" + (k.hidden ? ", hidden" : ""), 226, r);
        if (side(r, 220, 104, k.hidden ? "Show" : "Hide", k.hidden ? "eye" : "eye-off")) ask("report", "POST", "forms/" + k.id + "/report", "{}");
        const bool sure = p.sure == k.id;
        if (side(r, 110, 104, sure ? "Really?" : "Delete", "trash", sure ? MG_BUTTON_DANGER : MG_BUTTON_GHOST)) { if (sure) { ask("report", "DELETE", "forms/" + k.id); p.sure.clear(); } else p.sure = k.id; }
        id_pop();
    }
    mg_scroll_end();
}

} // namespace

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
        p.token = j["token"].text(); p.recovery = j["recovery"].text(); p.tab = p.door = 0; p.listed = p.summed = false;
        wipe(p.back, sizeof p.back);
        about(j);
    } else if (doing == "start" || doing == "code") {
        about(j);
        if (doing == "code") { p.code[0] = 0; mg_notify(MG_SUCCESS, "Pro is on", "Thank you!", 4); mg_burst("confetti", g->mx, g->my); }
    } else if (doing == "list") { p.mine = list(j["forms"]); p.shared = list(j["shared"]); p.listed = true; }
    else if (doing == "keep") { p.listed = false; p.last = p.sent; mg_notify(MG_SUCCESS, "Saved in your account", "Open it on any computer where you sign in.", 4); }
    else if (doing == "drop" || doing == "drop shared") p.listed = false;
    else if (doing == "password") mg_notify(MG_SUCCESS, "The password is changed", "Everywhere else you are signed out now.", 5);
    else if (doing == "out" || doing == "gone") sign_out();
    else if (doing == "codes") { p.codes.clear(); for (auto& c : j["codes"].a) p.codes += (p.codes.empty() ? "" : "\n") + c.text(); p.summed = false; }
    else if (doing == "give") { mg_notify(MG_SUCCESS, "Done", (j["name"].text() + " gets it at the next start.").c_str(), 4); p.who[0] = 0; p.summed = false; }
    else if (doing == "report") p.summed = false;
    else if (doing == "sums") {
        auto n = [&](const char* k) { return json_num(j[k].n); };
        p.sums = n("accounts") + (j["accounts"].n == 1 ? " account, " : " accounts, ") + n("pro") + " with Pro, " + n("codes") + " codes not used yet, " + n("forms") + " forms in the marketplace";
        p.reported = list(j["reported"]);
    }
    return true;
}
void account_start() { g_start = true; }
void account_open(int tab) { load(); P().tab = tab; P().listed = P().summed = false; P().trouble.clear(); mg_modal_open("designer account"); }
bool account_on() { load(); return !P().token.empty(); }
std::string account_name() { return P().name; }
std::string account_token(const std::string& address) { load(); return address == P().at ? P().token : ""; }
bool account_owner(const std::string& address) { return P().owner && !account_token(address).empty(); }
bool account_kept(const std::string& mine) { return account_on() && !P().last.empty() && P().last == mine; }
void account_forget() { People& p = P(); if (p.wait.valid()) p.wait.wait(); p = People(); p.read = p.off = true; g_start = false; }

bool account_dialog(const std::string& mine, const std::string& title, std::string& chosen) {
    People& p = P();
    if (g_start && !p.looked) { p.looked = true; load(); if (!p.token.empty()) ask("start", "GET", "account"); }
    bool use = false;
    if (p.wait.valid() && p.wait.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        const Reply r = p.wait.get();
        const std::string doing = p.doing;
        if (account_answer(doing, r) && doing == "open") {
            Json j; Form f; Project q; std::string err;
            json_read(r.body, j);
            chosen = j["text"].text();
            use = is_project(chosen) ? project_parse(q, chosen, err) : form_parse(f, chosen.c_str(), err);
            if (use) { p.last = chosen; snprintf(p.title, sizeof p.title, "%s", j["name"].text().c_str()); } else p.trouble = "This form cannot be opened: " + err;
        }
    }
    if (p.wait.valid()) g->animating = true;
    if (!mg_modal_begin("designer account", p.token.empty() ? "Your MeGUI account" : p.name.c_str(), 600)) { p.sure.clear(); p.codes.clear(); return use; }
    load();
    if (market_address().empty()) mg_empty("cloud-off", "No server", "Accounts are on the server of the marketplace. Type its address under Market, Address.", 0);
    else if (p.token.empty()) door();
    else if (!p.recovery.empty()) recovery();
    else {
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
    if (use) mg_popup_close();
    mg_modal_end();
    return use;
}

} // namespace mg
