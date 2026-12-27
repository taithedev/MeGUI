// Projects: several pages in one file, and the way from one to the other.
//   megui project 1
//   project title="My app" start=home change=slide
//   ==== home
//   megui form 1 ...
#include "internal.h"
#include "form.h"

namespace mg {
namespace {
std::map<std::string, Project>& projects() { static std::map<std::string, Project> p; return p; }
const char* const CHANGES[] = {"fade", "slide", "rise", "none"};
Form* shown(Project& p) { return project_form(p, p.now); }
int show(Project& p, int page, bool back) {
    if (page < 0 || page >= (int)p.pages.size()) return 0;
    if (page == p.now) return 1;
    if (!back && p.now >= 0) { p.was.push_back(p.pages[(size_t)p.now].name); if (p.was.size() > 100) p.was.erase(p.was.begin()); }
    p.now = p.asked = page;
    if (Form* f = shown(p)) { f->went.clear(); f->themed = nullptr; f->came = g && g->animOn && p.change != "none" ? 0.f : 1.f; f->comes = p.change == "slide" ? (back ? -1 : 1) : p.change == "rise" ? 2 : 0; }
    return 1;
}
bool make_forms(Project& p, std::string& err) {
    for (auto& q : p.pages) {
        Form& f = form_make((p.name + "/" + q.name).c_str());
        if (!form_parse(f, q.text.c_str(), err)) { err = "Page " + q.name + ", " + err; return false; }
        f.window = p.name;
    }
    return true;
}
void drop_forms(const Project& p) { for (auto& q : p.pages) mg_form_free((p.name + "/" + q.name).c_str()); }
}

Project* project_get(const char* name) { auto it = projects().find(name ? name : ""); return it == projects().end() ? nullptr : &it->second; }
Form* project_form(Project& p, int page) { return page >= 0 && page < (int)p.pages.size() ? form_get((p.name + "/" + p.pages[(size_t)page].name).c_str()) : nullptr; }
void project_follow(Project& p) {
    p.drawn = p.asked = p.now; // its events stay valid when the page changes now
    Form* f = shown(p);
    if (!f || f->went.empty()) return;
    const std::string to = f->went;
    f->went.clear();
    if (to == "back") mg_project_back(p.name.c_str()); else show(p, p.find(to), false);
    p.asked = p.drawn; // what follows in this frame is about the click
}
int Project::find(const std::string& page) const { for (size_t k = 0; k < pages.size(); k++) if (pages[k].name == page) return (int)k; return -1; }
std::string page_name(const Project& p, const std::string& wanted, int except) { // letters, digits, space, - and _, and only once
    std::string base;
    for (char c : wanted) if ((u8)c >= 128 || isalnum((u8)c) || c == ' ' || c == '-' || c == '_') base += c;
    while (!base.empty() && base.front() == ' ') base.erase(0, 1);
    size_t most = 40;
    if (base.size() > most) { while (most && ((u8)base[most] & 0xC0) == 0x80) most--; base.resize(most); }
    while (!base.empty() && base.back() == ' ') base.pop_back();
    if (base.empty() || base == "back" || base == "close") base = "page";
    std::string n = base;
    for (int k = 2;; k++) { const int at = p.find(n); if (at < 0 || at == except) return n; n = base + " " + std::to_string(k); }
}
bool is_project(const std::string& text) { const size_t a = text.find_first_not_of(" \t\r\n"); return a != text.npos && text.compare(a, 14, "megui project ") == 0; }
std::string project_text(const Project& p) {
    std::string o = "megui project 1\nproject title=" + form_quote(p.title) + " start=" + form_quote(p.pages.empty() ? "" : p.pages[(size_t)std::max(0, std::min(p.start, (int)p.pages.size() - 1))].name);
    if (p.change != "fade") o += " change=" + p.change;
    o += "\n";
    for (auto& q : p.pages) { o += "==== " + q.name + "\n" + q.text; if (o.back() != '\n') o += "\n"; }
    return o;
}
bool project_parse(Project& p, const std::string& text, std::string& err) {
    Project n;
    n.name = p.name; n.path = p.path;
    if (!is_project(text)) { err = "This is not a MeGUI project"; return false; }
    std::string start;
    int line = 0;
    for (auto& raw : form_lines(text)) {
        std::string s = raw;
        if (!s.empty() && s.back() == '\r') s.pop_back();
        line++;
        if (s.compare(0, 5, "==== ") == 0) {
            if (n.pages.size() >= 100) { err = "Too many pages"; return false; }
            n.pages.push_back({page_name(n, s.substr(5), -1), ""});
        } else if (!n.pages.empty()) n.pages.back().text += s + "\n";
        else if (s.compare(0, 14, "megui project ") == 0) { float v = 0; if (!form_read_num(s.substr(14), v) || v > 1) { err = "This project was made by a newer version of MeGUI"; return false; } }
        else if (s.compare(0, 8, "project ") == 0) {
            std::vector<std::pair<std::string, std::string>> all;
            if (!form_words(s, all)) { err = "Line " + std::to_string(line) + ": a quote is missing at the end"; return false; }
            for (auto& q : all) {
                if (q.first == "title") n.title = q.second;
                if (q.first == "start") start = q.second;
                if (q.first == "change") for (const char* c : CHANGES) if (q.second == c) n.change = c;
            }
        }
    }
    if (n.pages.empty()) { err = "The project has no pages"; return false; }
    for (auto& q : n.pages) { Form f; if (!form_parse(f, q.text.c_str(), err)) { err = "Page " + q.name + ", " + err; return false; } }
    n.start = std::max(0, n.find(start));
    p = std::move(n);
    return true;
}
} // namespace mg

using namespace mg;
namespace {
Project* get(const char* name) { return project_get(name); }
std::string answer;
const char* give(std::string s) { answer = std::move(s); return answer.c_str(); }
}
extern "C" {
int mg_project_parse(const char* project, const char* text) {
    Project n;
    std::string err;
    n.name = project ? project : "";
    if (!project_parse(n, text ? text : "", err)) { g_error = "Project: " + err; return 0; }
    if (Project* old = get(project)) drop_forms(*old);
    mg_form_free(project);
    Project& p = projects()[n.name] = std::move(n);
    make_forms(p, err);
    show(p, p.start, true);
    if (Form* f = shown(p)) f->came = 1; // the first one is just there
    return 1;
}
int mg_project_load(const char* project, const char* path) {
    std::string s;
    if (!form_read(path, s)) { g_error = std::string("Cannot read ") + (path ? path : ""); return 0; }
    if (!mg_project_parse(project, s.c_str())) return 0;
    get(project)->path = path; get(project)->file = s;
    return 1;
}
const char* mg_project_source(const char* project) {
    Project* p = get(project);
    if (!p) return "";
    for (auto& q : p->pages) if (Form* f = form_get((p->name + "/" + q.name).c_str())) q.text = form_text(*f);
    return give(project_text(*p));
}
int mg_project_save(const char* project, const char* path) {
    Project* p = get(project);
    if (!p || !path || !form_write(path, mg_project_source(project))) { g_error = std::string("Cannot write ") + (path ? path : ""); return 0; }
    p->path = path;
    return 1;
}
void mg_project_free(const char* project) { if (Project* p = get(project)) { drop_forms(*p); projects().erase(p->name); } }
int mg_project_page_count(const char* project) { Project* p = get(project); return p ? (int)p->pages.size() : 0; }
const char* mg_project_page(const char* project, int index) { Project* p = get(project); return give(p && index >= 0 && index < (int)p->pages.size() ? p->pages[(size_t)index].name : ""); }
const char* mg_project_form(const char* project, const char* page) { Project* p = get(project); const int k = !p ? -1 : page && *page ? p->find(page) : p->now; return give(k < 0 ? "" : p->name + "/" + p->pages[(size_t)k].name); }
int mg_project_add(const char* project, const char* page, const char* form) {
    const std::string n = project ? project : "", text = form && *form ? form : "megui form 1\nform title=\"New page\" size=480,360\n";
    Form f;
    std::string err;
    if (!form_parse(f, text.c_str(), err)) { g_error = "Form: " + err; return 0; }
    Project& p = projects()[n];
    p.name = n;
    if (p.pages.size() >= 100 || (page && p.find(page) >= 0)) { g_error = p.pages.size() >= 100 ? "Too many pages" : "There is a page with this name"; return 0; }
    if (p.pages.empty() && p.title.empty()) p.title = f.title;
    p.pages.push_back({page_name(p, page ? page : "", -1), text});
    Form& made = form_make((n + "/" + p.pages.back().name).c_str());
    form_parse(made, text.c_str(), err);
    made.window = n;
    if (p.now < 0) { p.now = p.asked = 0; made.came = 1; }
    return 1;
}
int mg_project_go(const char* project, const char* page) {
    Project* p = get(project);
    const int k = p && page ? p->find(page) : -1;
    if (k < 0) { g_error = std::string("There is no page named \"") + (page ? page : "") + "\""; return 0; }
    return show(*p, k, false);
}
int mg_project_back(const char* project) {
    Project* p = get(project);
    while (p && !p->was.empty()) { const int k = p->find(p->was.back()); p->was.pop_back(); if (k >= 0 && k != p->now) return show(*p, k, true); }
    return 0;
}
const char* mg_project_now(const char* project) { Project* p = get(project); return give(p && p->now >= 0 ? p->pages[(size_t)p->now].name : ""); }
}
