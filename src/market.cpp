// The marketplace in the designer: forms of others, and yours for them. What the server is like is in marketplace/.
#include "json.h"
#include "account.h"
#include "pro.h"
#include <future>

namespace mg {
namespace {

struct Offer { std::string id, name, about, group, author, text, badge; bool pick = false; int likes = 0, used = 0; bool less = false, liked = false, flagged = false; Form look; bool many = false; };
struct Own { std::string id, key, name, at; }; // at: the marketplace it is in
const char* const GROUPS[] = {"Everything", "Apps", "Sign in", "Settings", "Shop", "Games", "Data", "Messages", "Tools", "Media", "Other"};
struct Market {
    std::string address;
    bool read = false, more = false, asked = false;
    int tab = 0, group = 0, sort = 0, page = 0, sum = 0;
    char find[64] = "", name[41] = "", about[101] = "", author[31] = "", where[200] = "";
    float typed = -1; // when the search changed
    std::vector<Offer> offers;
    std::vector<Own> own;
    std::string trouble, notice;
    struct News { std::string trouble, notice; bool more = false; };
    std::future<std::vector<Offer>> list; std::shared_ptr<News> listed;
    std::future<Reply> send; std::string sending; int drop = -1;
    std::vector<std::future<Reply>> small;
};
Market& M_() { static Market* m = new Market; return *m; } // never ended, so a slow answer cannot hold the program up at its end
std::string file(const char* n) { return user_file("MeGUI", n); }
void keep() {
    Market& m = M_();
    std::string o = "address " + form_quote(m.address) + "\nauthor " + form_quote(m.author) + "\n";
    for (auto& w : m.own) o += "form id=" + w.id + " key=" + form_quote(w.key) + " name=" + form_quote(w.name) + " at=" + form_quote(w.at) + "\n";
    form_write(file("market.txt").c_str(), o);
}
void load() {
    Market& m = M_();
    if (m.read) return;
    m.read = true;
    m.address = MG_MARKET;
    std::string s;
    if (form_read(file("market.txt").c_str(), s)) for (size_t p = 0; p < s.size();) {
        const size_t e = std::min(s.find('\n', p), s.size());
        const std::string l = s.substr(p, e - p);
        p = e + 1;
        std::vector<std::pair<std::string, std::string>> w;
        const size_t gap = l.find(' ');
        if (gap == l.npos) continue;
        const std::string what = l.substr(0, gap);
        if (!form_words((what == "form" ? "" : "v=") + l.substr(gap + 1), w) || w.empty()) continue;
        if (what == "address" && !w[0].second.empty()) m.address = w[0].second;
        else if (what == "author") snprintf(m.author, sizeof m.author, "%s", w[0].second.c_str());
        else if (what == "form") { Own o; for (auto& q : w) (q.first == "id" ? o.id : q.first == "key" ? o.key : q.first == "at" ? o.at : o.name) = q.second; if (!o.id.empty() && !o.key.empty()) m.own.push_back(o); }
    }
    snprintf(m.where, sizeof m.where, "%s", m.address.c_str());
}
std::string plain(const std::string& s, size_t most) { std::string o; for (char c : s) if (o.size() < most) o += (unsigned char)c < 32 ? ' ' : c; while (!o.empty() && s.size() > most && ((unsigned char)o.back() & 0x80)) o.pop_back(); return o; }
std::string escape(const std::string& s) { std::string o; for (unsigned char c : s) { char b[4]; if (isalnum(c)) o += (char)c; else { snprintf(b, sizeof b, "%%%02X", c); o += b; } } return o; }
std::string why(const Reply& r) { Json j; return !r.error.empty() ? r.error : json_read(r.body, j) && !j["error"].text().empty() ? plain(j["error"].text(), 200) : "The marketplace said " + std::to_string(r.status); }
bool offer(const Json& j, Offer& o) {
    std::string err;
    o.id = j["id"].text(); o.name = plain(j["name"].text(), 40); o.about = plain(j["about"].text(), 100); o.group = plain(j["group"].text(), 30); o.author = plain(j["author"].text(), 30);
    if (j["badge"].text() == "owner" || j["badge"].text() == "verified") o.badge = j["badge"].text();
    o.pick = j["pick"].b;
    o.likes = (int)clampf((float)j["likes"].n, 0, 1e9f); o.used = (int)clampf((float)j["downloads"].n, 0, 1e9f);
    if (o.id.size() != 16 || o.id.find_first_not_of("0123456789abcdef") != o.id.npos) return false;
    o.text = market_clean(j["text"].text(), err, &o.less);
    if (o.text.empty()) return false;
    Project p;
    o.many = is_project(o.text);
    if (o.many) { if (!project_parse(p, o.text, err)) return false; return form_parse(o.look, p.pages[(size_t)p.start].text.c_str(), err); }
    return form_parse(o.look, o.text.c_str(), err);
}
void ask_list() {
    Market& m = M_();
    if (m.list.valid()) return; // the next one starts when this one is there
    m.asked = true;
    m.trouble.clear();
    const std::string url = m.address + "/api/forms?page=" + std::to_string(m.page) + "&sort=" + (m.sort == 1 ? "liked" : m.sort == 2 ? "used" : "new") + (m.group ? "&group=" + escape(GROUPS[m.group]) : "") + (*m.find ? "&q=" + escape(m.find) : "");
    auto news = m.listed = std::make_shared<Market::News>();
    m.list = std::async(std::launch::async, [url, news] {
        std::vector<Offer> o;
        const Reply r = http("GET", url);
        Json j;
        if (r.status != 200 || !json_read(r.body, j) || j["forms"].kind != Json::Array) { news->trouble = r.status == 200 ? "There is no marketplace at this address" : why(r); return o; }
        news->more = j["more"].b; news->notice = plain(j["notice"].text(), 200);
        for (auto& f : j["forms"].a) { Offer q; if (o.size() < 50 && offer(f, q)) o.push_back(std::move(q)); }
        return o;
    });
}
template <class T> bool there(std::future<T>& f) { return f.valid() && f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; }
void tell(const std::string& id, const char* what) { Market& m = M_(); const std::string url = m.address + "/api/forms/" + id + "/" + what, me = strcmp(what, "report") && !strstr(what, "pick") ? "" : account_owner(m.address) ? account_token(m.address) : ""; m.small.push_back(std::async(std::launch::async, [url, me] { return http("POST", url, "{}", me); })); }
void again() { M_().page = 0; M_().asked = false; }

void browse(std::string& chosen, bool& use) {
    Market& m = M_();
    mg_row_begin(3);
    char before[64];
    memcpy(before, m.find, sizeof before);
    mg_search("##market find", m.find, sizeof m.find, "Search");
    if (strcmp(before, m.find)) m.typed = g->time;
    if (mg_combo("##market group", &m.group, GROUPS, (int)(sizeof GROUPS / sizeof *GROUPS))) again();
    const char* const SORTS[] = {"New", "Liked", "Used"};
    if (mg_combo("##market sort", &m.sort, SORTS, 3)) again();
    mg_row_end();
    if (m.typed >= 0 && (g->time - m.typed > .5f || g->time < m.typed)) { m.typed = -1; again(); }
    if (there(m.list)) { m.offers = m.list.get(); m.trouble = m.listed->trouble; m.more = m.listed->more; if (!m.page) m.notice = m.listed->notice; }
    if (!m.asked) ask_list();
    m.small.erase(std::remove_if(m.small.begin(), m.small.end(), [](std::future<Reply>& f) { return there(f); }), m.small.end());
    if (!m.notice.empty()) mg_alert("From the owner", m.notice.c_str(), MG_INFO, nullptr);
    const bool boss = account_owner(m.address);
    mg_scroll_begin("##market all", 420);
    top().gap = 14;
    const int cols = std::max(1, (int)((top().w + 14) / 230));
    const float w = (top().w - 14 * (float)(cols - 1)) / (float)cols, high = floorf(w * .72f);
    const bool busy = m.list.valid();
    if (!m.trouble.empty() && !busy) { mg_empty("cloud-off", "This did not work", m.trouble.c_str(), 0); if (mg_button_ex("Try again", "refresh", 0)) m.asked = false; }
    else if (m.offers.empty() && !busy) mg_empty("inbox", *m.find || m.group ? "Nothing found" : "Nothing here yet", *m.find || m.group ? "Try another word or group." : "Be the first to share a form.", 0);
    else if (m.offers.empty()) mg_spinner(28);
    for (size_t k = 0; k < m.offers.size();) {
        const Rect row = alloc(0, high + 62);
        const bool seen = intersect(row, g->clips.back()).h > 0;
        for (int x = 0; x < cols && k < m.offers.size(); x++, k++) {
            if (!seen) continue;
            Offer& o = m.offers[k];
            const Rect c{row.x + (w + 14) * (float)x, row.y, w, high};
            id_push(o.id.c_str());
            const u64 id = hash_id("card");
            const Hit h = hit(id, c);
            const float v = anim(id, 0, h.hover ? 1.f : 0.f, 20);
            panel(c, M(MG_METRIC_CARD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .22f), v), mix(T(MG_COL_BORDER), T(MG_COL_ACCENT), v));
            clip_push(c.inset(1));
            o.look.name = "market:" + o.id;
            form_mini(o.look, c.inset(10 - 3 * v), true);
            clip_pop();
            focus_ring(h, c, M(MG_METRIC_CARD_RADIUS));
            text_fit(c.x + 2, c.b() + 13, w - (boss ? 88 : 62), fsz(), 1, T(MG_COL_TEXT), o.name.c_str());
            text_fit(c.x + 2, c.b() + 30, w - 4, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), (o.about.empty() ? o.group : o.about).c_str());
            float x2 = c.x + 2 + text_fit(c.x + 2, c.b() + 46, w - 24, fsz() - 2, 0, T(MG_COL_TEXT_FAINT), ("by " + o.author).c_str());
            if (!o.badge.empty()) x2 += 4 + badge(o.badge, x2 + 4, c.b() + 46, 13);
            const std::string rest = std::string(o.many ? ", with pages" : "") + (o.less ? ", without its code and links" : "");
            if (!rest.empty() && x2 < c.r() - 20) text_fit(x2, c.b() + 46, c.r() - x2, fsz() - 2, 0, T(MG_COL_TEXT_FAINT), rest.c_str());
            if (o.pick) { const char* const PICKED = "Picked"; const float pw = pill_w(PICKED); rect({c.x + 8, c.y + 5, pw, 20}, 7, {T(MG_COL_WINDOW).r, T(MG_COL_WINDOW).g, T(MG_COL_WINDOW).b, 1}); pill(c.x + 8, c.y + 15, PICKED, MG_INFO); }
            if (boss) { // puts it first for everybody
                const Rect s{c.r() - 82, c.b() + 3, 20, 20};
                const Hit hs = hit(hash_id("pick"), s);
                icon("star", s.cx(), s.cy(), 13, o.pick ? T(MG_COL_WARNING) : hs.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT));
                focus_ring(hs, s, 4);
                if (hs.click) { o.pick = !o.pick; tell(o.id, o.pick ? "pick" : "unpick"); }
                if (hs.hover) mg_tooltip(o.pick ? "No longer first" : "Pick it: it comes first for everybody");
            }
            const Rect like{c.r() - 56, c.b() + 3, 32, 20}, flag{c.r() - 20, c.b() + 3, 20, 20};
            const Hit hl = hit(hash_id("like"), like), hf = hit(hash_id("flag"), flag);
            icon("heart", like.x + 8, like.cy(), 13, o.liked ? T(MG_COL_DANGER) : hl.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT));
            text(like.x + 18, like.cy(), fsz() - 2, 0, T(MG_COL_TEXT_DIM), std::to_string(o.likes).c_str());
            icon("flag", flag.cx(), flag.cy(), 13, o.flagged ? T(MG_COL_WARNING) : hf.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT));
            focus_ring(hl, like, 4); focus_ring(hf, flag, 4);
            if (hl.click && !o.liked) { o.liked = true; o.likes++; tell(o.id, "like"); }
            if (hf.click && !o.flagged) { o.flagged = true; tell(o.id, "report"); if (account_owner(m.address)) mg_notify(MG_SUCCESS, "Hidden", "You can show it again under Account, Owner.", 4); else mg_notify(MG_INFO, "Reported", "Thank you. Forms that several people report are taken out.", 4); }
            if (hf.hover) mg_tooltip(boss ? "Hide it" : "Report it, for example when it is rude or not theirs");
            if (h.click) { chosen = o.text; use = true; tell(o.id, "used"); }
            id_pop();
        }
    }
    mg_scroll_end();
    if (m.page || m.more) {
        mg_row_begin(2);
        mg_disabled_begin(!m.page || busy);
        if (mg_button_ex("Back##market", "chevron-left", MG_BUTTON_GHOST)) { m.page--; m.asked = false; }
        mg_disabled_end();
        mg_disabled_begin(!m.more || busy);
        if (mg_button_ex("More##market", "chevron-right", MG_BUTTON_GHOST)) { m.page++; m.asked = false; }
        mg_disabled_end();
        mg_row_end();
    }
    mg_text_muted("A click opens a copy as a new form. Code and web links of others never come with it.");
}
void share(const std::string& mine) {
    Market& m = M_();
    std::string err, clean;
    bool less = false;
    clean = market_clean(mine, err, &less);
    mg_text_muted("Everybody can see, use and change what you share. Take out what is private first, such as names, prices and addresses.");
    mg_input_text("Name", m.name, sizeof m.name, "What it is", 0);
    mg_input_text("In one line", m.about, sizeof m.about, "What it is good for", 0);
    const std::string me = account_token(m.address);
    if (!me.empty()) { snprintf(m.author, sizeof m.author, "%s", account_name().c_str()); account_card(); mg_text_muted("It is shared with the name of your account."); }
    else {
        mg_input_text("Your name", m.author, sizeof m.author, "Everybody sees it. It can be made up", 0);
        if (mg_button_ex("Or sign in, so it is yours on every computer", "user", MG_BUTTON_GHOST)) { mg_popup_close(); account_open(ACCOUNT_SHARED); }
    }
    mg_combo("Group", &m.sum, GROUPS + 1, (int)(sizeof GROUPS / sizeof *GROUPS) - 1);
    if (less) mg_alert("Some things stay here", "Your own background code and links to web pages are not shared.", MG_INFO, nullptr);
    if (clean.size() > 65536) mg_alert("Too large", "64 KB is the most.", MG_WARNING, nullptr);
    static int sure = 0;
    mg_checkbox("I made this form, and everybody may use it", &sure);
    mg_disabled_begin(!sure || clean.empty() || clean.size() > 65536 || strlen(m.name) < 2 || !*m.author || m.send.valid());
    if (mg_button_ex(m.send.valid() ? "Sharing...##market" : "Share it##market", "upload", MG_BUTTON_ACCENT)) {
        const std::string body = "{\"name\":" + json_str(m.name) + ",\"about\":" + json_str(m.about) + ",\"author\":" + json_str(m.author) + ",\"group\":" + json_str(GROUPS[m.sum + 1]) + ",\"text\":" + json_str(clean) + "}", url = m.address + "/api/forms";
        m.sending = m.name; m.drop = -1; sure = 0;
        m.send = std::async(std::launch::async, [url, body, me] { return http("POST", url, body, me); });
    }
    mg_disabled_end();
}
void yours() {
    Market& m = M_();
    int shown = 0;
    for (size_t k = 0; k < m.own.size(); k++) {
        if (m.own[k].at != m.address) continue;
        shown++;
        const Rect r = alloc(0, 40);
        panel(r, M(MG_METRIC_FIELD_RADIUS), T(MG_COL_FIELD), T(MG_COL_BORDER));
        text_fit(r.x + 14, r.cy(), r.w - 150, fsz(), 1, T(MG_COL_TEXT), m.own[k].name.c_str());
        lay_push(Flow::V, {r.r() - 130, r.y + 4, 124, 32}, 0);
        id_push(m.own[k].id.c_str());
        mg_disabled_begin(m.send.valid());
        if (mg_button_ex("Take it out", "trash", MG_BUTTON_GHOST)) { const Own o = m.own[k]; m.drop = (int)k; m.send = std::async(std::launch::async, [o] { return http("DELETE", o.at + "/api/forms/" + o.id, "", o.key); }); }
        mg_disabled_end();
        id_pop();
        lay_pop();
    }
    if (account_on() && mg_button_ex("What your account shared", "user", 0)) { mg_popup_close(); account_open(ACCOUNT_SHARED); }
    if (!shown) mg_empty("upload", "You have not shared anything", "What you share from this computer is listed here, and you can take it out again.", 0);
}

} // namespace

std::string market_clean(const std::string& text, std::string& err, bool* less) {
    auto one = [&](const std::string& t, std::string& out) {
        Form f;
        if (!form_parse(f, t.c_str(), err)) return false;
        std::string code;
        if (!f.shader.empty()) { if (own_plain(f.shader, code)) f.shader = code; else { f.shader.clear(); f.background.clear(); if (less) *less = true; } }
        for (auto& i : f.items) if (i.goes.find(':') != i.goes.npos || i.goes.compare(0, 4, "www.") == 0) { i.goes.clear(); if (less) *less = true; }
        out = form_text(f);
        return true;
    };
    std::string o;
    if (less) *less = false;
    if (text.size() > 1u << 20) { err = "It is too large"; return ""; }
    if (!is_project(text)) return one(text, o) ? o : "";
    Project p;
    if (!project_parse(p, text, err)) return "";
    for (auto& q : p.pages) { if (!one(q.text, o)) return ""; q.text = o; }
    return project_text(p);
}
std::string market_address() { load(); return M_().address; }
std::string market_says(const Reply& r) { return why(r); }
void market_open(bool share_) { load(); M_().tab = share_ ? 1 : 0; again(); mg_modal_open("designer market"); }
void market_forget() { Market& m = M_(); if (m.list.valid()) m.list.wait(); if (m.send.valid()) m.send.wait(); for (auto& f : m.small) f.wait(); m = Market(); m.read = true; } // and reads no file, so there is no address

bool market_dialog(const std::string& mine, std::string& chosen) {
    bool use = false;
    if (!mg_modal_begin("designer market", "Marketplace", 860)) return false;
    Market& m = M_();
    load();
    if (there(m.send)) {
        const Reply r = m.send.get();
        Json j;
        if (m.drop >= 0) { if (r.status == 200 || r.status == 404) { m.own.erase(m.own.begin() + std::min((size_t)m.drop, m.own.size() - 1)); keep(); again(); mg_notify(MG_SUCCESS, "It is out", "Copies that people already have stay with them.", 4); } else mg_notify(MG_WARNING, "That did not work", why(r).c_str(), 6); }
        else if (r.status == 201 && json_read(r.body, j) && !j["id"].text().empty()) { m.own.push_back({j["id"].text(), j["key"].text(), m.sending, m.address}); keep(); m.name[0] = m.about[0] = 0; m.tab = 0; again(); mg_notify(MG_SUCCESS, "Shared", "Everybody can use it now.", 4); mg_burst("confetti", g->mx, g->my); }
        else mg_notify(MG_WARNING, "It was not shared", why(r).c_str(), 8);
        m.drop = -1;
    }
    if (m.address.empty()) { mg_empty("store", "No marketplace yet", "Type the address of one below. Everybody can run their own: it is the folder marketplace of MeGUI.", 0); m.tab = 3; }
    const char* const TABS[] = {"Browse", "Share this form", "Yours", "Address"};
    if (!m.address.empty()) mg_tabs("market", TABS, 4, &m.tab);
    if (m.tab == 0) browse(chosen, use);
    else if (m.tab == 1) share(mine);
    else if (m.tab == 2) yours();
    else {
        mg_input_text("Address", m.where, sizeof m.where, "https://", 0);
        if (mg_button_ex("Use it##market", "check", MG_BUTTON_ACCENT)) {
            std::string a = m.where;
            while (!a.empty() && (a.back() == '/' || a.back() == ' ')) a.pop_back();
            if (!a.empty() && a.find("://") == a.npos) a = "https://" + a;
            m.address = a.empty() ? MG_MARKET : a;
            keep(); m.offers.clear(); m.notice.clear(); again();
            if (!m.address.empty()) m.tab = 0;
        }
        mg_text_muted("Forms are read from there, and go there when you share one. Nothing else is sent.");
    }
    if (use) mg_popup_close();
    mg_modal_end();
    return use;
}

} // namespace mg
