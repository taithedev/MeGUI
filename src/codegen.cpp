// Writes a small program around a form, in each language. The form stays a file of its own, or goes into the program.
#include "form.h"

namespace mg {
namespace {

std::string stem(const Form& f) {
    std::string s = f.path.empty() ? f.name : f.path;
    size_t a = s.find_last_of("/\\");
    if (a != s.npos) s.erase(0, a + 1);
    a = s.find_last_of('.');
    if (a != s.npos && a > 0) s.resize(a);
    std::string o;
    for (char c : s) o += isalnum((u8)c) || c == '_' ? c : '_';
    if (o.empty() || isdigit((u8)o[0])) o = "form" + o;
    return o;
}
std::string pascal(const std::string& s) {
    std::string o;
    bool up = true;
    for (char c : s) { if (c == '_') { up = true; continue; } o += up ? (char)toupper((u8)c) : c; up = false; }
    return o.empty() ? "Form" : o;
}
std::string escaped(const std::string& s) { // for a normal string literal, in every language here
    std::string o;
    for (char c : s) if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c == '\n') o += "\\n"; else if ((u8)c >= 32) o += c;
    return o;
}
std::string one_line(std::string s) { for (char& c : s) if ((u8)c < 32) c = ' '; if (s.size() > 60) { s.resize(57); while (!s.empty() && ((u8)s.back() & 0xC0) == 0x80) s.pop_back(); if (!s.empty() && (u8)s.back() >= 0xC0) s.pop_back(); s += "..."; } return s; }

// How a language says the same few things. $n is the name of the control.
struct Speech {
    const char *comment, *when, *end;          // around a handler
    const char *flag, *number, *second, *index, *text, *nothing;
    int indent;
};
const Speech SPEECH[] = {
    {"//", "if (form.event(\"$n\")) {", "}", "bool on = form.on(\"$n\");", "float value = form.number(\"$n\");", "float low = form.number(\"$n\", 0), high = form.number(\"$n\", 1);", "int index = (int)form.number(\"$n\"); std::string choice = form.text(\"$n\");", "std::string text = form.text(\"$n\");", "", 8},
    {"//", "if (mg_form_event(form, \"$n\")) {", "}", "int on = mg_form_number(form, \"$n\", 0) != 0;", "float value = mg_form_number(form, \"$n\", 0);", "float low = mg_form_number(form, \"$n\", 0), high = mg_form_number(form, \"$n\", 1);", "int index = (int)mg_form_number(form, \"$n\", 0);", "const char* text = mg_form_text(form, \"$n\"); /* copy it to keep it */", "", 8},
    {"//", "if (form.Event(\"$n\"))\n{", "}", "bool on = form.On(\"$n\");", "float value = form.Number(\"$n\");", "float low = form.Number(\"$n\", 0), high = form.Number(\"$n\", 1);", "int index = (int)form.Number(\"$n\"); string choice = form.Text(\"$n\");", "string text = form.Text(\"$n\");", "", 4},
    {"//", "if form.event(\"$n\") {", "}", "let on = form.on(\"$n\");", "let value = form.number(\"$n\");", "let (low, high) = (form.number_at(\"$n\", 0), form.number_at(\"$n\", 1));", "let (index, choice) = (form.number(\"$n\") as i32, form.text(\"$n\"));", "let text = form.text(\"$n\");", "", 8},
    {"--", "if form:event(\"$n\") then", "end", "local on = form:on(\"$n\")", "local value = form:number(\"$n\")", "local low, high = form:number(\"$n\", 0), form:number(\"$n\", 1)", "local index, choice = form:number(\"$n\"), form:text(\"$n\") -- the first is 0", "local text = form:text(\"$n\")", "", 2},
    {"#", "if form.event(\"$n\"):", "", "on = form.on(\"$n\")", "value = form.number(\"$n\")", "low, high = form.number(\"$n\", 0), form.number(\"$n\", 1)", "index, choice = int(form.number(\"$n\")), form.text(\"$n\")", "text = form.text(\"$n\")", "pass", 4},
    {"//", "if (form.event(\"$n\")) {", "}", "const on = form.on(\"$n\");", "const value = form.number(\"$n\");", "const low = form.number(\"$n\", 0), high = form.number(\"$n\", 1);", "const index = form.number(\"$n\"), choice = form.text(\"$n\");", "const text = form.text(\"$n\");", "", 2},
    {"//", "if (form.event(\"$n\")) {", "}", "boolean on = form.on(\"$n\");", "float value = form.number(\"$n\");", "float low = form.number(\"$n\", 0), high = form.number(\"$n\", 1);", "int index = (int) form.number(\"$n\"); String choice = form.text(\"$n\");", "String text = form.text(\"$n\");", "", 12},
    {"//", "if (form.Event(\"$n\"))\n{", "}", "bool on = form.On(\"$n\");", "float value = form.Number(\"$n\");", "float low = form.Number(\"$n\", 0), high = form.Number(\"$n\", 1);", "int index = (int)form.Number(\"$n\"); string choice = form.Text(\"$n\");", "string text = form.Text(\"$n\");", "", 8},
    {"--", "form:on(\"$n\", function(value)", "end)", "print(\"$n is\", value)", "print(\"$n is\", value)", "print(\"$n goes from\", value[1], \"to\", value[2])", "print(\"$n is choice\", value)", "print(\"$n is\", value)", "", 0},
    {"//", "if (form.event(\"$n\")) {", "}", "const on = form.on(\"$n\");", "const value = form.number(\"$n\");", "const low = form.number(\"$n\", 0), high = form.number(\"$n\", 1);", "const index = form.number(\"$n\"), choice = form.text(\"$n\");", "const text = form.text(\"$n\");", "", 2},
    {"//", "if form.Event(\"$n\") then", "", "let on = form.On(\"$n\")\nprintfn \"%b\" on", "let value = form.Number(\"$n\")\nprintfn \"%g\" value", "let low, high = form.Number(\"$n\", 0), form.Number(\"$n\", 1)\nprintfn \"%g to %g\" low high", "let index, choice = int (form.Number(\"$n\")), form.Text(\"$n\")\nprintfn \"%d %s\" index choice", "let text = form.Text(\"$n\")\nprintfn \"%s\" text", "()", 4},
    {"'", "If form.Event(\"$n\") Then", "End If", "Dim isOn = form.On(\"$n\")", "Dim value = form.Number(\"$n\")", "Dim low = form.Number(\"$n\", 0), high = form.Number(\"$n\", 1)", "Dim index = CInt(form.Number(\"$n\")), choice = form.Text(\"$n\")", "Dim text = form.Text(\"$n\")", "", 12},
    {"#", "if ($form.Event('$n')) {", "}", "$on = $form.On('$n')", "$value = $form.Number('$n')", "$low = $form.Number('$n', 0); $high = $form.Number('$n', 1)", "$index = [int]$form.Number('$n'); $choice = $form.Text('$n')", "$text = $form.Text('$n')", "", 4},
};
static_assert(sizeof SPEECH / sizeof *SPEECH == MG_CODE_COUNT, "a language without its words");
std::string doubled(std::string s, char q) { for (size_t p = 0; (p = s.find(q, p)) != s.npos; p += 2) s.insert(p, 1, q); return s; } // quotes inside a text of C# and F#
// Visual Basic and PowerShell also end a text at the quotes of a typesetter.
std::string basic_text(const std::string& s) {
    std::string o = doubled(s, '"');
    for (int n : {0x9C, 0x9D}) { const std::string q = {'\xE2', '\x80', (char)n}, w = "\" & ChrW(" + std::to_string(0x2000 + (n - 0x80)) + ") & \""; for (size_t p = 0; (p = o.find(q, p)) != o.npos; p += w.size()) o.replace(p, 3, w); }
    return o;
}
std::string shell_text(const std::string& s) {
    std::string o = doubled(s, '\'');
    for (int n = 0x98; n <= 0x9B; n++) { const std::string q = {'\xE2', '\x80', (char)n}; for (size_t p = 0; (p = o.find(q, p)) != o.npos; p += 6) o.insert(p, q); }
    return o;
}

void put(std::string& o, int indent, const std::string& text) { // each line of text, indented
    for (auto& l : form_lines(text)) o += (l.empty() ? "" : std::string((size_t)indent, ' ') + l) + "\n";
}
std::string named(const char* pattern, const std::string& name) {
    std::string s = pattern;
    for (size_t p; (p = s.find("$n")) != s.npos;) s.replace(p, 2, name);
    return s;
}
std::string roblox_action(const FormItem& i, const std::string& gives);
std::string handlers(const Form& f, int lang) {
    const Speech& s = SPEECH[lang];
    const int step = lang == MG_CODE_LUA || lang == MG_CODE_JAVASCRIPT || lang == MG_CODE_TYPESCRIPT ? 2 : 4;
    std::string o;
    for (auto& i : f.items) {
        const char v = FORM_KINDS[i.kind].value;
        if (!*form_gives(i)) continue; // nothing people can change
        put(o, s.indent, named(s.when, i.name));
        const std::string label = one_line(i.text.empty() ? i.name : i.text);
        put(o, s.indent + step, std::string(s.comment) + " " + FORM_KINDS[i.kind].title + " \"" + label + "\"" + (form_acts(i.kind) ? " was clicked" : i.kind == F_COUNTDOWN ? " came to its end" : " was changed"));
        const char* read = form_acts(i.kind) ? s.nothing : v == 'b' ? s.flag : v == 'r' ? s.second : v == 'i' ? s.index : v == 'n' || v == 'k' ? s.number : s.text;
        std::string on;
        const FormAction* a = form_action(i, on);
        const std::string ready = lang == MG_CODE_LUAU ? roblox_action(i, form_gives(i)) : "";
        if (!ready.empty()) { put(o, s.indent + step, ready); read = ""; }
        else if (a) put(o, s.indent + step, std::string(s.comment) + " To do: " + a->title + (on.empty() ? "" : " (" + one_line(on) + ")"));
        if (*read) put(o, s.indent + step, named(read, i.name));
        if (*s.end) put(o, s.indent, s.end);
    }
    if (!f.clips.empty() && (lang == MG_CODE_CPP || lang == MG_CODE_C || lang == MG_CODE_TYPESCRIPT)) {
        std::string all;
        for (auto& c : f.clips) all += (all.empty() ? "" : ", ") + c.name;
        const std::string& one = f.clips[0].name;
        put(o, s.indent, "// Animations: " + all + ". To start one: " + (lang == MG_CODE_CPP ? "form.play(\"" + one + "\")" : lang == MG_CODE_C ? "mg_form_play(form, \"" + one + "\")" : "play(\"" + one + "\")"));
    }
    if (o.empty() && (lang == MG_CODE_PYTHON || lang == MG_CODE_FSHARP)) put(o, s.indent, lang == MG_CODE_PYTHON ? "pass" : "()");
    return o;
}
std::string max_text(const FormItem& i) { const std::string m = form_num(i.hi > 0 ? i.hi : 1); return m; }
// What the function of a control does, for Unity. on is text somebody typed, so it only goes into the code as a string.
std::string unity_action(const FormItem& i, const std::string& gives) {
    std::string on;
    const FormAction* a = form_action(i, on);
    if (!a) return "";
    const std::string id = a->id, q = "\"" + escaped(on) + "\"", key = "\"" + escaped(i.name) + "\"", none = "Debug.LogWarning(" + std::string("\"There is no \" + ") + q + ")";
    const bool flag = gives == "switch";
    if (id == "scene") return "UnityEngine.SceneManagement.SceneManager.LoadScene(" + q + "); // it has to be in File > Build Profiles > Scene List";
    if (id == "again") return "Time.timeScale = 1;\nUnityEngine.SceneManagement.SceneManager.LoadScene(UnityEngine.SceneManagement.SceneManager.GetActiveScene().name);";
    if (id == "quit") return "Application.Quit(); // does nothing in the editor, only in the finished game";
    if (id == "pause") return flag ? "Time.timeScale = on ? 0 : 1;" : "Time.timeScale = Time.timeScale == 0 ? 1 : 0;";
    if (id == "volume") return "AudioListener.volume = value / " + max_text(i) + "f;";
    if (id == "mute") return flag ? "AudioListener.pause = on;" : "AudioListener.pause = !AudioListener.pause;";
    if (id == "fullscreen") return flag ? "Screen.fullScreen = on;" : "Screen.fullScreen = !Screen.fullScreen;";
    if (id == "quality") return "QualitySettings.SetQualityLevel(Mathf.Clamp(index, 0, QualitySettings.names.Length - 1));";
    if (id == "show") return "foreach (Transform t in Resources.FindObjectsOfTypeAll<Transform>()) // also finds what is hidden\n    if (t.name == " + q + " && t.gameObject.scene.IsValid()) t.gameObject.SetActive(" + (flag ? "on" : "!t.gameObject.activeSelf") + ");";
    if (id == "sound") return "GameObject thing = GameObject.Find(" + q + ");\nif (thing != null && thing.TryGetComponent(out AudioSource sound)) sound.Play();\nelse " + none + ";";
    if (id == "call") {
        const size_t dot = on.find_last_of('.');
        const std::string who = dot == on.npos ? "" : on.substr(0, dot), what = dot == on.npos ? on : on.substr(dot + 1), value = flag ? ", on" : gives == "number" ? ", value" : gives == "text" ? ", text" : gives == "choice" ? ", index" : "";
        const std::string send = "SendMessage(\"" + escaped(what) + "\"" + value + ");";
        return who.empty() ? send + " // a function with this name in any script on this object" : "GameObject thing = GameObject.Find(\"" + escaped(who) + "\");\nif (thing != null) thing." + send + " // a function with this name in any script on it\nelse Debug.LogWarning(\"There is no " + escaped(escaped(who)) + "\");";
    }
    if (id == "save") return (flag ? "PlayerPrefs.SetInt(" + key + ", on ? 1 : 0);" : gives == "number" ? "PlayerPrefs.SetFloat(" + key + ", value);" : gives == "choice" ? "PlayerPrefs.SetInt(" + key + ", index);" : gives == "text" ? "PlayerPrefs.SetString(" + key + ", text);" : "PlayerPrefs.Save();");
    return "";
}
std::string roblox_action(const FormItem& i, const std::string& gives) {
    std::string on;
    const FormAction* a = form_action(i, on);
    if (!a) return "";
    const std::string id = a->id, q = "\"" + escaped(on) + "\"", value = gives == "click" ? "" : "value";
    if (id == "call") return "game:GetService(\"ReplicatedStorage\"):WaitForChild(" + q + "):FireServer(" + value + ") -- a RemoteEvent. The server decides what happens";
    if (id == "save") return "game:GetService(\"ReplicatedStorage\"):WaitForChild(\"Save\"):FireServer(\"" + escaped(i.name) + "\"" + (value.empty() ? "" : ", value") + ") -- a RemoteEvent. A script on the server puts it into a DataStore";
    if (id == "sound") return "game:GetService(\"SoundService\"):WaitForChild(" + q + "):Play()";
    if (id == "volume") return "game:GetService(\"SoundService\"):WaitForChild(\"Master\").Volume = value / " + max_text(i) + " -- a SoundGroup that your sounds are in";
    if (id == "show") return "local thing = game:GetService(\"Players\").LocalPlayer.PlayerGui:FindFirstChild(" + q + ", true)\nif thing then\n\tthing.Enabled = " + (gives == "switch" ? "value" : "not thing.Enabled") + " -- a ScreenGui\nend";
    if (id == "scene") return "game:GetService(\"ReplicatedStorage\"):WaitForChild(\"Teleport\"):FireServer(" + q + ") -- a RemoteEvent. The server teleports with TeleportService";
    return "";
}
std::string unity_functions(const Form& f) { // a function for each control. MeGUIView finds them by the attribute
    std::string o;
    std::vector<std::string> used;
    for (auto& i : f.items) {
        const std::string gives = form_gives(i);
        if (gives.empty()) continue;
        std::string id;
        for (char c : i.name) id += isalnum((u8)c) ? c : '_';
        id = pascal(id);
        if (isdigit((u8)id[0])) id = "_" + id;
        id += gives == "click" ? "Clicked" : "Changed";
        std::string own = id;
        for (int n = 2; std::find(used.begin(), used.end(), own) != used.end(); n++) own = id + std::to_string(n);
        used.push_back(own);
        const char* with = gives == "switch" ? "bool on" : gives == "number" ? "float value" : gives == "range" ? "float low, float high" : gives == "choice" ? "int index, string choice" : gives == "choices" ? "int bits" : gives == "date" ? "int year, int month, int day" : gives == "color" ? "Color color" : gives == "text" ? "string text" : "";
        const std::string label = one_line(i.text.empty() ? i.name : i.text);
        o += "\n    [UIEvent(\"" + escaped(i.name) + "\")]\n    void " + own + "(" + with + ")\n    {\n        // " + FORM_KINDS[i.kind].title + " \"" + label + "\"" + (form_acts(i.kind) ? " was clicked" : i.kind == F_COUNTDOWN ? " came to its end" : " was changed") + "\n";
        for (auto& l : form_lines(unity_action(i, gives))) if (!l.empty()) o += "        " + l + "\n";
        o += "    }\n";
    }
    return o;
}
std::string raw_cpp(const std::string& s) { // several pieces: compilers limit the length of one
    std::string o;
    for (size_t p = 0; p < s.size();) {
        size_t n = std::min<size_t>(8000, s.size() - p);
        if (p + n < s.size()) { size_t e = s.rfind('\n', p + n); if (e != s.npos && e > p) n = e + 1 - p; else while (n > 1 && ((u8)s[p + n] & 0xC0) == 0x80) n--; }
        o += (p ? "\n" : "") + std::string("R\"megui(") + s.substr(p, n) + ")megui\"";
        p += n;
    }
    return o;
}
std::string raw_equals(const std::string& s, const char* open, const char* close) { // [==[ ... ]==]
    std::string e = "=";
    while (s.find("]" + e + "]") != s.npos) e += "=";
    return open + e + "[\n" + s + "]" + e + close;
}

} // namespace

const std::vector<FormAction> FORM_ACTIONS = {
    {"call", "Call a function of yours", "Object.Function", "Door.Open", ""},
    {"scene", "Load a scene", "Scene", "Level 1", "click"},
    {"again", "Start the scene again", "", "", "click"},
    {"quit", "Quit the game", "", "", "click"},
    {"pause", "Pause the game", "", "", "click switch"},
    {"show", "Show or hide something", "Its name", "Shop", "click switch"},
    {"sound", "Play a sound", "The object with it", "Door sound", "click"},
    {"volume", "Set the volume", "", "", "number"},
    {"mute", "Sound on or off", "", "", "click switch"},
    {"fullscreen", "Full screen", "", "", "click switch"},
    {"quality", "Set the graphics quality", "", "", "choice"},
    {"save", "Remember it", "", "", "switch number choice text click"},
};
const FormAction* form_action(const FormItem& i, std::string& on) {
    const size_t p = i.does.find(' ');
    const std::string id = i.does.substr(0, p), gives = form_gives(i);
    on = p == i.does.npos ? "" : i.does.substr(p + 1);
    for (auto& a : FORM_ACTIONS) if (id == a.id && !gives.empty() && (!*a.gives || (" " + std::string(a.gives) + " ").find(" " + gives + " ") != std::string::npos)) return *a.on && on.empty() ? nullptr : &a;
    return nullptr;
}
const char* form_gives(const FormItem& i) {
    if (form_acts(i.kind)) return "click";
    if (i.kind == F_PROGRESS || i.kind == F_GAUGE || i.kind == F_STAT || i.kind == F_EFFECT || i.kind == F_PARTICLES || i.kind == F_HEALTH || i.kind == F_QR || i.kind == F_ACTIVITY || i.kind == F_VOICE || i.kind == F_BATTERY || i.kind == F_TREND || (i.kind == F_INPUT && i.style == 2)) return "";
    switch (FORM_KINDS[i.kind].value) {
    case 'b': return "switch"; case 'n': case 'k': return "number"; case 'r': return "range"; case 'i': return "choice"; case 'm': return "choices";
    case 's': return "text"; case 'c': return "color"; case 'd': return "date"; default: return "";
    }
}

static std::string code_of(Form& f, const std::string& src, int lang, bool embed, bool project = false);
std::string form_code(Form& f, int lang, bool embed) { return code_of(f, form_text(f), lang, embed); }
std::string project_code(const Project& p, int lang, bool embed) { // one form with the controls of all pages, by their long names
    Form all;
    std::string err;
    all.name = p.name; all.path = p.path; all.title = p.title;
    for (auto& q : p.pages) { Form f; if (!form_parse(f, q.text.c_str(), err)) continue; for (auto& i : f.items) { if (!i.goes.empty() && i.kind == F_BUTTON) continue; all.items.push_back(i); all.items.back().name = q.name + "/" + i.name; } }
    return code_of(all, project_text(p), lang, embed, true);
}
static std::string code_of(Form& f, const std::string& src, int lang, bool embed, bool project) {
    if (lang < 0 || lang >= MG_CODE_COUNT) return "";
    const std::string name = stem(f), file = name + ".megui";
    std::string body = handlers(f, lang);
    std::string o;
    switch (lang) {
    case MG_CODE_CPP:
        o = "#include <megui.hpp>\nnamespace ui = megui;\n\n";
        if (embed) o += "static const char* const FORM =\n" + raw_cpp(src) + ";\n\n";
        o += "int main() {\n    ui::Form form(\"" + name + "\");\n    if (!form." + (embed ? "parse(FORM)" : "load(\"" + file + "\")") + ") { std::fprintf(stderr, \"%s\\n\", mg_error()); return 1; }\n    return form.run([&] {\n" + body + "    });\n}\n";
        break;
    case MG_CODE_C:
        o = "#include <megui.h>\n#include <stdio.h>\n\n";
        if (embed) { o += "static const char* const FORM =\n"; for (auto& l : form_lines(src)) o += "    \"" + escaped(l) + "\\n\"\n"; o.back() = ';'; o += "\n\n"; }
        o += "int main(void) {\n    const char* form = \"" + name + "\";\n    if (!mg_form_" + (embed ? "parse(form, FORM)" : "load(form, \"" + file + "\")") + " || !mg_form_open(form)) { fprintf(stderr, \"%s\\n\", mg_error()); return 1; }\n    while (mg_app_begin()) {\n        mg_form_window(form, MG_WINDOW_FILL);\n" + body + "        mg_app_end();\n    }\n    mg_app_close();\n    return 0;\n}\n";
        break;
    case MG_CODE_CSHARP: {
        o = "using MeGUI;\n\n";
        std::string q = src;
        for (size_t p = 0; (p = q.find('"', p)) != q.npos; p += 2) q.insert(p, "\"");
        o += "var form = Form." + (embed ? "Parse(\"" + name + "\", @\"" + q + "\")" : "Load(\"" + file + "\")") + ";\nform.Run(() =>\n{\n" + body + "});\n";
        break;
    }
    case MG_CODE_RUST: {
        std::string h = "#";
        while (src.find("\"" + h) != src.npos) h += "#";
        o = "use megui::Form;\n\n";
        if (embed) o += "const FORM: &str = r" + h + "\"" + src + "\"" + h + ";\n\n";
        o += "fn main() -> Result<(), megui::Error> {\n    let form = Form::" + (embed ? "parse(\"" + name + "\", FORM)" : "load(\"" + file + "\")") + "?;\n    form.run(|_ui| {\n" + body + "    })\n}\n";
        break;
    }
    case MG_CODE_LUA:
        o = "local ui = require \"megui\"\n\nlocal form = ui.Form." + (embed ? "parse(\"" + name + "\", " + raw_equals(src, "[", "]") + ")" : "load(\"" + file + "\")") + "\nform:run(function()\n" + body + "end)\n";
        break;
    case MG_CODE_PYTHON:
        o = "import megui as ui\n\nform = ui.Form." + (embed ? "parse(\"" + name + "\", \"\"\"" + [&] { std::string q; for (auto& l : form_lines(src)) q += escaped(l) + "\n"; return q; }() + "\"\"\")" : "load(\"" + file + "\")") + "\n\n\ndef frame():\n" + body + "\n\nform.run(frame)\n";
        break;
    case MG_CODE_JAVASCRIPT: case MG_CODE_TYPESCRIPT: {
        std::string q;
        for (size_t k = 0; k < src.size(); k++) { if (src[k] == '`' || src[k] == '\\' || (src[k] == '$' && k + 1 < src.size() && src[k + 1] == '{')) q += '\\'; q += src[k]; }
        const std::string made = "ui.Form." + (embed ? "parse(\"" + name + "\", `" + q + "`)" : "load(\"" + file + "\")");
        o = "import * as ui from \"megui\";\n\n";
        if (lang == MG_CODE_JAVASCRIPT) o += "const form = " + made + ";\nform.run(() => {\n" + body + "});\n";
        else {
            auto names = [](const std::vector<std::string>& v) { std::string s; for (auto& n : v) s += (s.empty() ? "\"" : " | \"") + escaped(n) + "\""; return s.empty() ? std::string("never") : s; };
            std::vector<std::string> controls, clips;
            for (auto& i : f.items) controls.push_back(i.name);
            for (auto& c : f.clips) clips.push_back(c.name);
            const std::string type = pascal(name) + (pascal(name) == "Form" ? "Window" : "");
            o += "// The names in the form. A wrong one is an error while you type, not when the program runs.\ntype Control = " + names(controls) + ";\ntype Animation = " + names(clips) + ";\n";
            o += "interface " + type + " extends Omit<ui.Form, \"event\" | \"on\" | \"number\" | \"text\" | \"set\" | \"enable\" | \"visible\"> {\n  event(control: Control): boolean;\n  on(control: Control): boolean;\n  number(control: Control, part?: number): number;\n  text(control: Control): string;\n"
                 "  set(control: Control, value: string | number | boolean, part?: number): boolean;\n  enable(control: Control, on?: boolean): boolean;\n  visible(control: Control, on?: boolean): boolean;\n}\n\n";
            o += "const form: " + type + " = " + made + ";\nexport const play = (animation: Animation): boolean => form.setProperty(\"\", \"play\", animation);\n\nform.run(() => {\n" + body + "});\n";
        }
        break;
    }
    case MG_CODE_JAVA: {
        o = "import megui.Form;\n\npublic class " + pascal(name) + " {\n";
        if (embed) { o += "    static final String FORM = \"\"\"\n"; for (auto& l : form_lines(src)) o += "        " + escaped(l) + "\n"; o += "        \"\"\";\n\n"; }
        o += "    public static void main(String[] args) {\n        Form form = Form." + (embed ? "parse(\"" + name + "\", FORM)" : "load(\"" + file + "\")") + ";\n        form.run(() -> {\n" + body + "        });\n    }\n}\n";
        break;
    }
    case MG_CODE_UNITY: {
        std::string q = src;
        for (size_t p = 0; (p = q.find('"', p)) != q.npos; p += 2) q.insert(p, "\"");
        o = "using MeGUI;\nusing UnityEngine;\n\n// Put this on an object in the scene." + std::string(embed ? "" : " Drag " + file + " onto \"File\".") + " Other scripts can have functions for the same form: derive them from MeGUIFunctions.\npublic class " + pascal(name) + " : MeGUIView\n{\n";
        if (embed) o += "    protected override Form Load() => Form.Parse(\"" + name + "\", @\"" + q + "\");\n";
        const std::string all = unity_functions(f);
        o += (embed || all.empty() ? all : all.substr(1)) + "}\n";
        break;
    }
    case MG_CODE_LUAU:
        if (project) { // several pages are an app, and form would be only one of them
            const std::string call = "form:on(\"";
            for (size_t p = 0; (p = body.find(call, p)) != body.npos; p += call.size()) if (!p || body[p - 1] == '\n') body.replace(p, 4, "app");
        }
        o = "-- A LocalScript. MeGUI is the ModuleScript in ReplicatedStorage.\nlocal MeGUI = require(game:GetService(\"ReplicatedStorage\"):WaitForChild(\"MeGUI\"))\n\nlocal " + std::string(project ? "app = MeGUI.project(" : "form = MeGUI.form(") + raw_equals(src, "[", "]") + ")\n\n" + body;
        break;
    case MG_CODE_FSHARP:
        o = "open MeGUI\n\nlet form = Form." + (embed ? "Parse(\"" + name + "\", @\"" + doubled(src, '"') + "\")" : "Load(\"" + file + "\")") + "\n\nform.Run(fun () ->\n" + body + ")\n";
        break;
    case MG_CODE_VISUAL_BASIC:
        o = "Imports MeGUI\n\nModule Program\n";
        if (embed) o += "    Const Source = \"" + basic_text(src) + "\"\n\n";
        o += "    Sub Main()\n        Dim form = MeGUI.Form." + (embed ? "Parse(\"" + name + "\", Source)" : "Load(\"" + file + "\")") + "\n        form.Run(Sub()\n" + body + "        End Sub)\n    End Sub\nEnd Module\n";
        break;
    case MG_CODE_POWERSHELL:
        o = "Import-Module MeGUI\n\n$form = [MeGUI.Form]::" + (embed ? "Parse('" + name + "', '" + shell_text(src) + "')" : "Load(\"$PSScriptRoot/" + file + "\")") + "\n\nui.run.form $form {\n" + body + "}\n";
        break;
    default: break;
    }
    return o;
}

} // namespace mg
