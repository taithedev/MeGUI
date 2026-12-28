// Text editing: single-line fields and multi-line areas.
#include "internal.h"

namespace mg {

enum { K_ENTER = 257, K_TAB = 258, K_BACK = 259, K_DEL = 261, K_RIGHT = 262, K_LEFT = 263, K_DOWN = 264, K_UP = 265, K_PGUP = 266, K_PGDN = 267, K_HOME = 268, K_END = 269, K_KPENTER = 335 };

static int prev_cp(const std::string& s, int i) { if (i <= 0) return 0; i--; while (i > 0 && ((u8)s[(size_t)i] & 0xC0) == 0x80) i--; return i; }
static int next_cp(const std::string& s, int i) { int n = (int)s.size(); if (i >= n) return n; i++; while (i < n && ((u8)s[(size_t)i] & 0xC0) == 0x80) i++; return i; }
static bool wordch(char c) { return isalnum((u8)c) || c == '_' || ((u8)c & 0x80); }
static int word_left(const std::string& s, int i) {
    while (i > 0 && !wordch(s[(size_t)i - 1])) i--;
    while (i > 0 && wordch(s[(size_t)i - 1])) i--;
    return i;
}
static int word_right(const std::string& s, int i) {
    int n = (int)s.size();
    while (i < n && !wordch(s[(size_t)i])) i++;
    while (i < n && wordch(s[(size_t)i])) i++;
    return i;
}
static int line_start(const std::string& s, int i) { while (i > 0 && s[(size_t)i - 1] != '\n') i--; return i; }
static int line_end(const std::string& s, int i) { int n = (int)s.size(); while (i < n && s[(size_t)i] != '\n') i++; return i; }

static int index_at(const std::string& s, int a, int b, float x, float size, int face) {
    const char *base = s.data(), *p = base + a, *e = base + b;
    float w = 0;
    while (p < e) {
        const char* q = p;
        utf8(q, e);
        float cw = text_w(p, q, size, face);
        if (x < w + cw * .5f) break;
        w += cw;
        p = q;
    }
    return (int)(p - base);
}

static void snapshot(TextState& t, const std::string& s, int typing) {
    if (typing && t.typing == typing && !t.undo.empty()) return; // group a run of typing
    if (t.undo.empty() || t.undo.back().s != s) t.undo.push_back({s, t.cur});
    if (t.undo.size() > 200) t.undo.erase(t.undo.begin());
    t.redo.clear();
    t.typing = typing;
}
static bool erase_sel(TextState& t, std::string& s) {
    if (t.cur == t.sel) return false;
    int a = std::min(t.cur, t.sel), b = std::max(t.cur, t.sel);
    s.erase((size_t)a, (size_t)(b - a));
    t.cur = t.sel = a;
    return true;
}
static void insert(TextState& t, std::string& s, std::string add, int cap, bool multi) {
    erase_sel(t, s);
    std::string clean;
    for (char c : add) {
        if (c == '\r' || c == 0) continue;
        if (!multi && (c == '\n' || c == '\t')) c = ' ';
        clean += c;
    }
    int room = cap - 1 - (int)s.size();
    if (room <= 0) return;
    if ((int)clean.size() > room) {
        int n = room;
        while (n > 0 && ((u8)clean[(size_t)n] & 0xC0) == 0x80) n--; // never split a character
        clean.resize((size_t)n);
    }
    s.insert((size_t)t.cur, clean);
    t.cur += (int)clean.size();
    t.sel = t.cur;
}

static void focus_init(u64 id, const std::string& s, bool multi, bool all) {
    TextState n;
    n.id = id;
    n.eatsTab = multi;
    n.cur = (int)s.size();
    n.sel = all ? 0 : n.cur;
    if (multi) n.cur = n.sel = 0;
    g->edit = std::move(n);
    g->session++;
    g->focusVisible = false;
}

// Shared keyboard handling. Returns true when the text changed; sets done on Enter or Escape.
static bool keyboard(TextState& t, std::string& s, int cap, bool multi, unsigned flags, float size, int face, float pageH, bool& done) {
    bool ro = (flags & MG_TEXT_READ_ONLY) != 0, changed = false;
    std::string before = s;
    auto keys = g->keys;
    g->keys.clear();
    for (Key k : keys) {
        bool cmd = (k.mods & (2 | 8)) != 0, sh = (k.mods & 1) != 0;
        auto move = [&](int to) { t.cur = to; if (!sh) t.sel = to; t.typing = 0; t.reveal = true; };
        float keep = -1;
        switch (k.key) {
        case K_LEFT: move(!sh && t.cur != t.sel && !cmd ? std::min(t.cur, t.sel) : cmd ? word_left(s, t.cur) : prev_cp(s, t.cur)); break;
        case K_RIGHT: move(!sh && t.cur != t.sel && !cmd ? std::max(t.cur, t.sel) : cmd ? word_right(s, t.cur) : next_cp(s, t.cur)); break;
        case K_HOME: move(cmd || !multi ? 0 : line_start(s, t.cur)); break;
        case K_END: move(cmd || !multi ? (int)s.size() : line_end(s, t.cur)); break;
        case K_UP: case K_DOWN: case K_PGUP: case K_PGDN: {
            if (!multi) { g->keys.push_back(k); break; }
            int n = k.key == K_UP || k.key == K_DOWN ? 1 : std::max(1, (int)pageH - 1);
            bool up = k.key == K_UP || k.key == K_PGUP;
            int ls = line_start(s, t.cur);
            keep = t.wantX >= 0 ? t.wantX : text_w(s.data() + ls, s.data() + t.cur, size, face);
            int at = t.cur;
            for (int i = 0; i < n; i++) {
                if (up) { int a = line_start(s, at); if (!a) { at = 0; break; } at = line_start(s, a - 1); }
                else { int a = line_end(s, at); if (a >= (int)s.size()) { at = a; break; } at = a + 1; }
            }
            int a = line_start(s, at);
            move(index_at(s, a, line_end(s, a), keep, size, face));
            break;
        }
        case K_BACK:
            if (ro) break;
            snapshot(t, s, 2);
            if (!erase_sel(t, s) && t.cur > 0) { int a = cmd ? word_left(s, t.cur) : prev_cp(s, t.cur); s.erase((size_t)a, (size_t)(t.cur - a)); t.cur = t.sel = a; }
            t.reveal = true;
            break;
        case K_DEL:
            if (ro) break;
            snapshot(t, s, 2);
            if (!erase_sel(t, s)) { int b = cmd ? word_right(s, t.cur) : next_cp(s, t.cur); s.erase((size_t)t.cur, (size_t)(b - t.cur)); }
            t.reveal = true;
            break;
        case K_ENTER: case K_KPENTER:
            if (!multi) { done = g->entered = true; break; }
            if (ro) break;
            {
                snapshot(t, s, 0);
                int a = line_start(s, std::min(t.cur, t.sel)), b = a;
                while (b < (int)s.size() && b < t.cur && (s[(size_t)b] == ' ' || s[(size_t)b] == '\t')) b++;
                insert(t, s, "\n" + s.substr((size_t)a, (size_t)(b - a)), cap, true); // keep indentation
                t.reveal = true;
            }
            break;
        case K_TAB:
            if (!multi) { g->keys.push_back(k); break; }
            if (ro) break;
            snapshot(t, s, 0);
            if (sh) {
                int a = line_start(s, t.cur), n = 0;
                while (n < 4 && a + n < (int)s.size() && s[(size_t)(a + n)] == ' ') n++;
                s.erase((size_t)a, (size_t)n);
                t.cur = t.sel = std::max(a, t.cur - n);
            } else insert(t, s, "    ", cap, true);
            t.reveal = true;
            break;
        case 256: done = true; break;
        default:
            if (!cmd) break;
            if (k.key == 'A') { t.sel = 0; t.cur = (int)s.size(); }
            else if ((k.key == 'C' || k.key == 'X') && t.cur != t.sel) {
                int a = std::min(t.cur, t.sel), b = std::max(t.cur, t.sel);
                if (!(flags & MG_TEXT_PASSWORD)) clipboard_set(s.substr((size_t)a, (size_t)(b - a)));
                if (k.key == 'X' && !ro) { snapshot(t, s, 0); erase_sel(t, s); }
            } else if (k.key == 'V' && !ro) { snapshot(t, s, 0); insert(t, s, clipboard_get(), cap, multi); t.reveal = true; }
            else if (k.key == 'Z' && !sh && !ro && !t.undo.empty()) {
                t.redo.push_back({s, t.cur}); s = t.undo.back().s; t.cur = t.sel = std::min((int)s.size(), t.undo.back().cur); t.undo.pop_back(); t.typing = 0; t.reveal = true;
            } else if ((k.key == 'Y' || (k.key == 'Z' && sh)) && !ro && !t.redo.empty()) {
                t.undo.push_back({s, t.cur}); s = t.redo.back().s; t.cur = t.sel = std::min((int)s.size(), t.redo.back().cur); t.redo.pop_back(); t.typing = 0; t.reveal = true;
            } else if (k.key != 'C' && k.key != 'X') g->keys.push_back(k); // leave app shortcuts alone
        }
        t.wantX = keep;
    }
    if (!g->chars.empty() && !(g->mods & 2 && !(g->mods & 4)) && !ro) {
        cue(MG_SOUND_TYPE);
        snapshot(t, s, g->chars != " " ? 1 : 0);
        insert(t, s, g->chars, cap, multi);
        t.reveal = true;
        t.wantX = -1;
    }
    g->chars.clear();
    changed = s != before;
    if (changed || !keys.empty()) t.blink = 0;
    return changed;
}

bool edit_line(u64 id, const Rect& r, char* buf, int cap, const char* hint, unsigned flags, bool center, bool* done) {
    float size = M(MG_METRIC_FONT_SIZE);
    std::string s(buf);
    Hit h = hit(id, r);
    if (h.hover) g->cursor = 1;
    bool on = g->focus == id && !disabled(), changed = false, finished = false;
    if (on && g->edit.id != id) focus_init(id, s, false, !g->pressed[0]);
    if (!on && g->edit.id == id) g->edit.id = 0;
    TextState& t = g->edit;
    // Password bullets are one character each, so measure what is shown.
    auto shown = [&](const std::string& v) {
        if (!(flags & MG_TEXT_PASSWORD)) return v;
        std::string o;
        for (int i = 0; i < (int)v.size(); i = next_cp(v, i)) o += "\xE2\x80\xA2";
        return o;
    };
    auto to_shown = [&](int i) { if (!(flags & MG_TEXT_PASSWORD)) return i; int n = 0; for (int k = 0; k < i; k = next_cp(s, k)) n++; return n * 3; };
    auto from_shown = [&](int i) { if (!(flags & MG_TEXT_PASSWORD)) return i; int k = 0; for (int n = 0; n < i / 3; n++) k = next_cp(s, k); return k; };
    if (on) {
        t.cur = std::min(t.cur, (int)s.size());
        t.sel = std::min(t.sel, (int)s.size());
        changed = keyboard(t, s, cap, false, flags, size, 0, 1, finished);
    }
    std::string v = shown(s);
    float full = text_w(v.data(), v.data() + v.size(), size, 0), ox = center && full < r.w ? (r.w - full) * .5f : 0;
    if (on) {
        if (h.held || h.click) {
            int at = from_shown(index_at(v, 0, (int)v.size(), g->mx - r.x - ox + t.sx, size, 0));
            if (g->pressed[0] && g->dbl) { t.sel = word_left(s, std::min((int)s.size(), at + 1)); t.cur = word_right(s, t.sel); t.dragging = false; }
            else if (g->pressed[0]) { t.cur = at; if (!(g->mods & 1)) t.sel = at; t.dragging = true; }
            else if (t.dragging) t.cur = at;
            t.blink = 0;
            t.typing = 0;
        }
        float cx = text_w(v.data(), v.data() + to_shown(t.cur), size, 0);
        if (cx - t.sx > r.w - 2) t.sx = cx - r.w + 2;
        if (cx - t.sx < 0) t.sx = cx;
        t.sx = clampf(t.sx, 0, std::max(0.f, full - r.w + 2));
    }
    float sx = on ? t.sx : 0;
    clip_push(r);
    if (on && t.cur != t.sel) {
        float a = text_w(v.data(), v.data() + to_shown(std::min(t.cur, t.sel)), size, 0), b = text_w(v.data(), v.data() + to_shown(std::max(t.cur, t.sel)), size, 0);
        rect({r.x + ox + a - sx, r.cy() - size * .7f, b - a, size * 1.4f}, 3, fade(T(MG_COL_ACCENT), .4f));
    }
    if (v.empty() && hint) text_fit(r.x, r.cy(), r.w, size, 0, T(MG_COL_TEXT_FAINT), hint);
    else if (on) text(r.x + ox - sx, r.cy(), size, 0, T(MG_COL_TEXT), v.data(), v.data() + v.size());
    else text_fit(r.x + ox, r.cy(), r.w, size, 0, T(MG_COL_TEXT), v.data(), v.data() + v.size());
    if (on) {
        t.blink += g->dt;
        g->animating = true;
        float cx = r.x + ox + text_w(v.data(), v.data() + to_shown(t.cur), size, 0) - sx;
        if (fmodf(t.blink, 1.1f) < .6f || !g->animOn) rect({cx - .5f, r.cy() - size * .62f, 1.4f, size * 1.24f}, .7f, T(MG_COL_ACCENT2));
    }
    clip_pop();
    if (changed) { memcpy(buf, s.data(), s.size()); buf[s.size()] = 0; }
    if (finished) { g->focus = 0; g->edit.id = 0; }
    if (done) *done = finished;
    return changed;
}

// ---- code coloring ----------------------------------------------------------------

static bool keyword(const char* s, size_t n) {
    static const char* const words[] = {"and", "as", "async", "await", "bool", "break", "case", "char", "class", "const", "continue", "def", "do", "double", "else", "elseif", "end", "enum", "export", "extern", "false", "float", "fn", "for", "foreach", "from", "func", "function", "if", "impl", "import", "in", "int", "let", "local", "loop", "match", "mod", "mut", "namespace", "new", "nil", "not", "null", "or", "private", "pub", "public", "ref", "repeat", "return", "self", "static", "string", "struct", "switch", "template", "then", "this", "true", "type", "until", "use", "using", "var", "void", "where", "while"};
    for (const char* w : words) if (strlen(w) == n && !memcmp(w, s, n)) return true;
    return false;
}
static void code_line(float x, float cy, float size, int face, const char* s, const char* e) {
    Col base = T(MG_COL_TEXT), kw = mix(T(MG_COL_ACCENT2), base, .1f), str = T(MG_COL_SUCCESS), num = T(MG_COL_WARNING), dim = T(MG_COL_TEXT_FAINT), fn = mix(T(MG_COL_ACCENT2), base, .55f);
    const char* p = s;
    while (p < e) {
        const char* q = p + 1;
        Col c = base;
        bool comment = (*p == '-' && q < e && *q == '-' && (q + 1 >= e || q[1] == ' ' || q[1] == '[' || p == s)) || (*p == '/' && q < e && *q == '/');
        if (comment) { q = e; c = dim; }
        else if (*p == '"' || *p == '\'' || *p == '`') { while (q < e && *q != *p) q += *q == '\\' && q + 1 < e ? 2 : 1; if (q < e) q++; c = str; }
        else if (isdigit((u8)*p)) { while (q < e && (isalnum((u8)*q) || *q == '.')) q++; c = num; }
        else if (wordch(*p)) { while (q < e && wordch(*q)) q++; c = keyword(p, (size_t)(q - p)) ? kw : q < e && *q == '(' ? fn : base; }
        else { while (q < e && !wordch(*q) && !strchr("\"'`-/", *q)) q++; c = mix(base, dim, .35f); }
        x += text(x, cy, size, face, c, p, q);
        p = q;
    }
}
void code_text(float x, float cy, float size, const char* s, const char* e) { code_line(x, cy, size, 2, s, e); }

bool edit_area(u64 id, const Rect& r, char* buf, int cap, unsigned flags) {
    bool code = (flags & MG_TEXT_CODE) != 0;
    int face = code ? 2 : 0;
    float size = M(MG_METRIC_FONT_SIZE), lh = floorf(size * 1.5f);
    std::string s(buf);
    int total = 1 + (int)std::count(s.begin(), s.end(), '\n');
    float gut = 0;
    if (flags & MG_TEXT_LINE_NUMBERS) gut = text_w("0", nullptr, size - 1, face) * std::max(2, (int)std::to_string(total).size()) + 22;
    Rect view = r.inset(1), body{view.x + gut + 8, view.y + 7, view.w - gut - 18, view.h - 14};
    Hit h = hit(id, {view.x, view.y, view.w - 10, view.h});
    if (h.hover) g->cursor = 1;
    bool on = g->focus == id && !disabled(), changed = false, done = false;
    State& sc = st(hash(id, "area"));
    if (on && g->edit.id != id) { focus_init(id, s, true, false); g->edit.sy = sc.a[0]; }
    if (!on && g->edit.id == id) g->edit.id = 0;
    TextState& t = g->edit;
    float& sy = sc.a[0];
    float& sx = sc.a[1];
    if (on) {
        t.cur = std::min(t.cur, (int)s.size());
        t.sel = std::min(t.sel, (int)s.size());
        changed = keyboard(t, s, cap, true, flags, size, face, body.h / lh, done);
        total = 1 + (int)std::count(s.begin(), s.end(), '\n');
    }
    std::vector<int> starts;
    starts.reserve((size_t)total);
    starts.push_back(0);
    for (int i = 0; i < (int)s.size(); i++) if (s[(size_t)i] == '\n') starts.push_back(i + 1);
    auto line_of = [&](int i) { return (int)(std::upper_bound(starts.begin(), starts.end(), i) - starts.begin()) - 1; };
    auto end_of = [&](int l) { return l + 1 < (int)starts.size() ? starts[(size_t)l + 1] - 1 : (int)s.size(); };
    float content = total * lh, maxY = std::max(0.f, content - body.h);
    if (mouse_in(view) && g->wheel != 0 && maxY > 0) { sy -= g->wheel * lh * 3; g->wheel = 0; }
    if (on) {
        if (h.held || h.click) {
            int l = std::max(0, std::min(total - 1, (int)floorf((g->my - body.y + sy) / lh)));
            int at = index_at(s, starts[(size_t)l], end_of(l), g->mx - body.x + sx, size, face);
            if (g->pressed[0] && g->dbl) { t.sel = word_left(s, std::min((int)s.size(), at + 1)); t.cur = word_right(s, t.sel); t.dragging = false; }
            else if (g->pressed[0]) { t.cur = at; if (!(g->mods & 1)) t.sel = at; t.dragging = true; }
            else if (t.dragging && at != t.cur) { t.cur = at; t.reveal = true; }
            t.blink = 0; t.typing = 0; t.wantX = -1;
        }
        if (t.reveal) {
            int l = line_of(t.cur);
            float cy = l * lh, cx = text_w(s.data() + starts[(size_t)l], s.data() + t.cur, size, face);
            if (cy < sy) sy = cy;
            if (cy + lh > sy + body.h) sy = cy + lh - body.h;
            if (cx < sx) sx = std::max(0.f, cx - 30);
            if (cx > sx + body.w - 8) sx = cx - body.w + 30;
            t.reveal = false;
        }
    }
    sy = clampf(sy, 0, maxY);
    clip_push(view);
    int first = std::max(0, (int)(sy / lh)), last = std::min(total - 1, (int)((sy + body.h + 14) / lh) + 1);
    int curLine = on ? line_of(t.cur) : -1;
    int a = std::min(t.cur, t.sel), b = std::max(t.cur, t.sel);
    for (int l = first; l <= last; l++) {
        float y = body.y + l * lh - sy;
        if (l == curLine) rect({view.x, y, view.w, lh}, 0, fade(T(MG_COL_TEXT), .04f));
        if (gut > 0) {
            std::string n = std::to_string(l + 1);
            text(view.x + gut - 10 - text_w(n.c_str(), nullptr, size - 1, face), y + lh * .5f, size - 1, face, l == curLine ? T(MG_COL_TEXT_DIM) : T(MG_COL_TEXT_FAINT), n.c_str());
        }
    }
    if (gut > 0) rect({view.x + gut - 2, view.y, 1, view.h}, 0, T(MG_COL_BORDER));
    clip_push({body.x - 2, view.y, body.w + 12, view.h});
    for (int l = first; l <= last; l++) {
        int s0 = starts[(size_t)l], s1 = end_of(l);
        float y = body.y + l * lh - sy, x = body.x - sx;
        if (on && a != b && b > s0 && a <= s1) {
            float x0 = text_w(s.data() + s0, s.data() + std::max(a, s0), size, face), x1 = text_w(s.data() + s0, s.data() + std::min(b, s1), size, face) + (b > s1 ? 6.f : 0.f);
            rect({x + x0, y, x1 - x0, lh}, 2, fade(T(MG_COL_ACCENT), .4f));
        }
        if (code) code_line(x, y + lh * .5f, size, face, s.data() + s0, s.data() + s1);
        else text(x, y + lh * .5f, size, face, T(MG_COL_TEXT), s.data() + s0, s.data() + s1);
    }
    if (on) {
        t.blink += g->dt;
        g->animating = true;
        float cx = body.x - sx + text_w(s.data() + starts[(size_t)curLine], s.data() + t.cur, size, face), cy = body.y + curLine * lh - sy;
        if (fmodf(t.blink, 1.1f) < .6f || !g->animOn) rect({cx - .5f, cy + 2, 1.5f, lh - 4}, .7f, T(MG_COL_ACCENT2));
    }
    clip_pop();
    if (maxY > 0) {
        float th = std::max(24.f, view.h * body.h / content), span = view.h - 8 - th;
        Rect track{view.r() - 9, view.y + 4, 9, view.h - 8};
        Hit bh = hit(hash(id, "bar"), track, false);
        if (bh.held) sy = clampf((g->my - track.y - th * .5f) / std::max(1.f, span), 0, 1) * maxY;
        rect({view.r() - 6, track.y + span * (sy / maxY), 3, th}, 1.5f, fade(T(MG_COL_TEXT_DIM), bh.hover || bh.held ? .6f : .3f));
    }
    clip_pop();
    if (changed) { memcpy(buf, s.data(), s.size()); buf[s.size()] = 0; }
    if (done) { g->focus = 0; g->edit.id = 0; }
    return changed;
}

} // namespace mg
