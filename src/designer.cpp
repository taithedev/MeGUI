// The visual designer for forms: toolbox, canvas, properties, outline, preview and code, all made with MeGUI itself.
#include "account.h"
#include "collab.h"
#include "connect.h"
#include "pro.h"
#include <array>

using namespace mg;

namespace {

const char* const PREVIEW = "designer preview";
struct Template { const char *name, *icon, *about, *text; };
const Template MOVING[] = { // for the Hub
    {"Opening", "star", "A logo that arrives, then the start", R"(megui form 1
form title=Opening size=520,360 animations="intro 2.6 once open\nidle 4 loop after=intro\nstart 0.6" background=nebula
particles magic at=160,24 size=200,170 items="color=#C7A6FFFF color2=#5AE0FFFF shape=3 amount=36 life=1.8 speed=40 way=270 spread=360 size=13 end=0 area=80 spin=120 sway=6 glow=90" anim="intro value 0=0 1.1=0 1.9=100"
shape ring at=190,34 size=140,140 style=ring value=8 accent=#5AE0FFFF fill=#A855F7FF glow=60 anim="intro scale 0=0,elastic 1.1=100\nintro turn 0=-180,out 1.1=0\nidle turn 0=0,linear 4=360"
shape logo at=218,62 size=84,84 style=star accent=#FFC247FF fill=#FF4D8DFF glow=70 anim="intro scale 0.4=0,back 1.1=100\nintro turn 0.4=-90,out 1.2=0\nidle scale 0=100 2=108 4=100\nstart scale 0=100,in 0.5=500\nstart fade 0.2=100 0.5=0"
label name at=0,196 size=520,0 text="Your name here" style=gradient accent=#5AE0FFFF align=center anchor=left,top,right anim="intro reveal 1=0,linear 1.8=100\nintro y 1=20,out 1.6=0"
label words at=0,232 size=520,0 text="Something great begins" style=dim align=center anchor=left,top,right anim="intro fade 1.6=0 2.1=100"
button go at=180,284 size=160,42 text=Start icon=play style=accent anchor=bottom plays="click start" anim="intro y 1.8=80,back 2.4=0\nintro fade 1.8=0 2.1=100\nidle glow 0=0 2=80 4=0"
)"},
    {"Game menu", "play", "Buttons that fly in and jump", R"(megui form 1
form title="Game menu" size=420,430 animations="intro 1.6 once open\nidle 3 loop after=intro\nhi 0.5" background=synthwave
particles stars at=0,0 size=420,150 items="color=#FFE27AFF color2=#FFFFFFFF shape=3 amount=30 life=1.6 speed=0 spread=0 size=12 end=0 area=100 spin=60 glow=90" anchor=left,top,right
label title at=0,34 size=420,0 text="STAR RUNNER" style=rainbow font=34 align=center anchor=left,top,right anim="intro y 0=-160,bounce 0.9=0\nidle scale 0=100 1.5=105 3=100"
label sub at=0,86 size=420,0 text="Press play to begin" style=dim align=center anchor=left,top,right anim="intro fade 0.7=0 1.1=100"
button play at=90,146 size=240,48 text=Play icon=play style=accent anchor=top plays="hover hi" anim="intro x 0.2=-360,back 0.9=0\nidle glow 0=0 1.5=90 3=0\nhi scale 0=100 0.2=108 0.5=100"
button options at=90,206 size=240,48 text=Options icon=settings style=glass anchor=top anim="intro x 0.35=360,back 1.05=0"
button friends at=90,266 size=240,48 text=Friends icon=users style=glass anchor=top anim="intro x 0.5=-360,back 1.2=0"
button quit at=90,326 size=240,48 text=Quit icon=log-out style=glass anchor=top anim="intro x 0.65=360,back 1.35=0"
)"},
    {"Loading", "refresh", "Shapes that dance while people wait", R"(megui form 1
form title=Loading size=380,260 animations="dance 1.6 loop open\nfill 4 loop open"
shape a at=94,60 size=36,36 style=ellipse accent=#4D8DFFFF glow=40 anim="dance y 0=0,out 0.3=-40,in 0.6=0\ndance sy 0=80 0.12=110 0.5=100 0.6=78 0.75=100 1.45=100 1.6=80"
shape b at=146,60 size=36,36 style=box radius=10 accent=#A855F7FF glow=40 anim="dance y 0.2=0,out 0.5=-40,in 0.8=0\ndance turn 0.2=0 0.8=180"
shape c at=198,60 size=36,36 style=triangle radius=6 accent=#FF4D8DFF glow=40 anim="dance y 0.4=0,out 0.7=-40,in 1=0\ndance turn 0.4=0 1=120"
shape d at=250,60 size=36,36 style=heart accent=#FFC247FF glow=40 anim="dance y 0.6=0,out 0.9=-40,in 1.2=0\ndance scale 1.2=100 1.35=125 1.6=100"
label text at=0,134 size=380,0 text="Getting things ready" style=shimmer align=center anchor=left,top,right
progress bar at=60,172 size=260,0 value=0 anchor=left,top,right anim="fill value 0=0,inout 1.2=35 1.8=42,inout 3=100 4=100"
)"},
    {"Celebration", "award", "Confetti and a cup", R"(megui form 1
form title=Celebration size=440,340 animations="party 2 once open\nagain 1.4\nidle 3 loop after=party"
particles confetti at=0,60 size=440,60 items="color=#FF5A8AFF color2=#4D8DFFFF shape=2 amount=80 life=2.2 speed=260 way=270 spread=80 fall=260 drag=1.2 size=9 end=9 spin=360 glow=0 area=80" anchor=left,top,right anim="party value 0=0 0.5=0 0.8=100"
particles sparks at=170,40 size=100,100 items="color=#FFF2B0FF color2=#FF8A1FFF shape=1 amount=70 life=0.8 speed=260 way=270 spread=360 fall=220 drag=1.5 size=4 end=1 glow=100" anim="party value 0=0 0.45=0,hold 0.5=100 1.2=0\nagain value 0=100 1.2=0"
icon cup at=170,40 size=100,100 icon=award color=#FFC247FF anim="party y 0=-260,bounce 0.9=0\nparty sx 0.33=100 0.42=125 0.6=100\nidle turn 0=-4 1.5=4 3=-4\nagain scale 0=100,out 0.2=130,elastic 1.2=100"
label title at=0,170 size=440,0 text="You did it!" style=wave font=30 align=center anchor=left,top,right anim="party scale 0.7=0,back 1.2=100"
label sub at=0,216 size=440,0 text="All 12 levels are done" style=dim align=center anchor=left,top,right anim="party fade 1.1=0 1.6=100"
button more at=140,262 size=160,40 text="Once more" icon=refresh style=accent anchor=bottom plays="click again" anim="party y 1.2=70,back 1.8=0\nparty fade 1.2=0 1.5=100"
)"},
};
const Template TEMPLATES[] = {
    {"Empty", "square", "Start from nothing", "megui form 1\nform title=\"My form\" size=480,340\n"},
    {"Sign in", "user", "Name, password and a button", R"(megui form 1
form title="Sign in" size=320,306
icon logo at=142,0 size=36,36 icon=user style=accent
label welcome at=0,48 size=320,0 text="Welcome back" style=title anchor=left,top,right
label sub at=0,76 size=320,0 text="Sign in to continue." style=dim anchor=left,top,right
input user at=0,112 size=320,0 text=Name hint="Your name" anchor=left,top,right
input password at=0,172 size=320,0 text=Password style=password anchor=left,top,right
checkbox remember at=0,234 size=320,0 text="Keep me signed in" value=true anchor=left,top,right
button ok at=0,272 size=320,34 text="Sign in" icon=arrow-right style=accent anchor=left,right,bottom
)"},
    {"Settings", "settings", "Tabs with cards", R"(megui form 1
form title=Settings size=520,396
tabs pages at=0,0 size=520,346 items="General\nSound\nLook" anchor=left,top,right,bottom
  card start at=0,0 size=254,186 text=Start icon=power
    toggle autostart at=0,0 size=226,0 text="Start with the computer" anchor=left,top,right
    toggle updates at=0,38 size=226,0 text="Install updates" value=true anchor=left,top,right
    combo language at=0,78 size=226,0 text=Language items="English\nDeutsch\nFrançais\nEspañol" anchor=left,top,right
  card you at=266,0 size=254,186 text=You icon=user anchor=left,top,right
    input name at=0,0 size=226,0 text=Name hint="Your name" anchor=left,top,right
    date birthday at=0,70 size=226,0 text=Birthday value=2000-05-17 anchor=left,top,right
  slider volume at=0,4 size=520,0 page=1 text=Volume value=70 format="%.0f%%" anchor=left,top,right
  toggle mute at=0,58 size=520,0 page=1 text="Silent at night" value=true anchor=left,top,right
  color accent at=0,4 size=520,0 page=2 text="Accent color" anchor=left,top,right
  chips extras at=0,48 size=520,0 page=2 items="Glow\nGlass\nAnimations" value=0,2 anchor=left,top,right
button cancel at=300,362 size=104,34 text=Cancel anchor=right,bottom
button save at=416,362 size=104,34 text=Save icon=check style=accent anchor=right,bottom
)"},
    {"Dashboard", "chart", "Numbers, a chart and a table", R"(megui form 1
form title=Dashboard size=640,440
stat visitors at=0,0 size=204,0 text=Visitors hint="+12%" value="24,310" style=success
stat sales at=218,0 size=204,0 text=Sales hint="+4%" value="$8,120" style=success
stat errors at=436,0 size=204,0 text=Errors hint="+3" value=17 style=error
card traffic at=0,112 size=422,196 text="This week" icon=chart anchor=left,top,right
  chart week at=0,0 size=394,144 text=Visitors items="12\n19\n15\n27\n24\n33\n29" style=area anchor=left,top,right
card share at=436,112 size=204,196 text=Goal icon=target anchor=top,right
  gauge goal at=0,4 size=176,0 text="of 30k" value=81 format="%.0f%%"
table orders at=0,322 size=640,118 items="Order | Customer | Total\n1042 | Ada | $120\n1043 | Linus | $75\n1044 | Grace | $310" anchor=left,top,right,bottom
)"},
    {"Player", "music", "Music controls", R"(megui form 1
form title=Player size=340,330 background=aurora
icon cover at=100,0 size=140,120 icon=music style=accent anchor=top
label song at=0,132 size=340,0 text="Northern Lights" style=title anchor=left,top,right
label artist at=0,160 size=340,0 text="The Demo Band" style=dim anchor=left,top,right
slider position at=0,188 size=340,0 text=Position value=35 format="%.0f%%" anchor=left,top,right
button previous at=50,248 size=72,36 icon=skip-back style=glass anchor=bottom
button play at=134,248 size=72,36 icon=play style=accent anchor=bottom
button next at=218,248 size=72,36 icon=skip-forward style=glass anchor=bottom
rating stars at=0,300 size=340,0 text="Your rating" value=4 anchor=left,right,bottom
)"},
    {"Contact", "mail", "A message to somebody", R"(megui form 1
form title="Write to us" size=420,372
label head at=0,0 size=420,0 text="How can we help?" style=title anchor=left,top,right
label sub at=0,30 size=420,0 text="We answer within a day." style=dim anchor=left,top,right
input name at=0,62 size=204,0 text=Name hint="Your name" anchor=left,top
input email at=216,62 size=204,0 text=Email hint="you@example.com" anchor=left,top,right
combo topic at=0,130 size=420,0 text=Topic items="A question\nA problem\nAn idea" anchor=left,top,right
textarea message at=0,174 size=420,146 anchor=left,top,right,bottom
button send at=290,338 size=130,34 text=Send icon=send style=accent anchor=right,bottom
)"},
    {"Checkout", "credit-card", "Steps and a summary", R"(megui form 1
form title=Checkout size=520,366
steps way at=0,0 size=520,0 items="Cart\nAddress\nPayment\nDone" value=1 anchor=left,top,right
input street at=0,74 size=300,0 text=Street hint="Street and number" anchor=left,top,right
input city at=0,140 size=300,0 text=City hint=City anchor=left,top,right
checkbox same at=0,210 size=300,0 text="Send the bill there too" value=true anchor=left,top,right
card sum at=316,74 size=204,170 text=Summary icon=box anchor=top,right
  stat total at=0,0 size=176,0 text=Total hint="3 things" value="$84"
alert free at=0,258 size=520,0 text="Free delivery" hint="Your order is over $50." style=success anchor=left,right,bottom
button back at=0,332 size=110,34 text=Back style=ghost anchor=left,bottom
button next at=380,332 size=140,34 text=Continue icon=arrow-right style=accent anchor=right,bottom
)"},
    {"Profile", "users", "A person, tags and a team", R"(megui form 1
form title=Profile size=380,330
avatar who at=0,0 size=380,0 text="Ada Lovelace" hint="Mathematician" style=online anchor=left,top,right
separator line1 at=0,56 size=380,0 anchor=left,top,right
markdown about at=0,72 size=380,0 text="Wrote the **first program**, for a machine that was never built." anchor=left,top,right
chips tags at=0,126 size=380,0 items="Numbers\nMachines\nPoetry" value=0,1 anchor=left,top,right
card team at=0,170 size=380,112 text=Team icon=users anchor=left,top,right,bottom
  avatar friend at=0,0 size=352,0 text="Charles Babbage" hint="Engineer" style=away anchor=left,top,right
button message at=0,296 size=184,34 text=Message icon=send style=accent anchor=left,bottom
button follow at=196,296 size=184,34 text=Follow icon=heart anchor=right,bottom
)"},
    {"Welcome", "sparkles", "A see-through window over space", R"(megui form 1
form title=Welcome size=440,300 background=galaxy backdrop=90 opacity=92
icon logo at=196,20 size=48,48 icon=sparkles style=accent anchor=top
label head at=0,86 size=440,0 text="Good to see you" style=title anchor=left,top,right
markdown sub at=40,118 size=360,0 text="Everything is ready. Where do you want to begin?" anchor=left,top,right
button start at=120,176 size=200,40 text="Get started" icon=arrow-right style=accent anchor=top radius=20 effect=shine motion=up
button tour at=120,226 size=200,34 text="Show me around" style=glass anchor=top radius=17 motion=up delay=0.1
)"},
};
const char* const LANGUAGES[] = {"C++", "C", "C#", "Rust", "Lua", "Python", "JavaScript", "Java", "Unity (C#)", "Roblox (Luau)", "TypeScript", "F#", "Visual Basic", "PowerShell"};
const char* const ENDINGS[] = {"cpp", "c", "cs", "rs", "lua", "py", "mjs", "java", "cs", "luau", "ts", "fs", "vb", "ps1"};

enum Drag { D_NONE, D_MOVE, D_SIZE, D_BOX, D_FORM, D_TURN };
struct Start { int id; Rect r; };
struct Past { std::string text; size_t at; }; // at: how many changes of others there were
struct Said { int id; std::string who, what; float at; };
struct Team { int id; std::string who, what, from, to; float at; }; // a step of anybody: the form before and after it
struct KeyAt { int item, prop; float t; };
struct Animate { // what the Animate tab shows and does
    std::string clip; float t = 0, speed = 1, from0 = 0; bool playing = false, once = false, autokey = true;
    int rec = 0; // 1: the next drag is recorded, 2: it is right now
    std::vector<KeyAt> keys, from; std::map<int, std::vector<AnimPart>> was; // picked, and how it was when the drag began
    int drag = 0; bool moved = false, fresh = false; float grab = 0, boxX = 0, boxY = 0, length = 1; // drag: 1 keys, 2 a box, 3 the time, 4 the end
    float zoom = 0, left = 0, scroll = 0; std::map<int, bool> open;
    struct Copied { std::string item; int prop; AnimKey key; }; std::vector<Copied> copied;
    float pace = 1, stagger = .08f;
    int openCurve = 1, openStarts = 0;
};
struct Designer {
    std::string form;
    bool creator = false; Animate a;
    int pen = 0; bool inked = false; unsigned ink = 0x5AA9FFFF; float inkWidth = 5; std::vector<std::pair<float, float>> stroke; // pen: 1 draws, 2 rubs out
    float turnFrom = 0, turnBy = 0, turnWas = 0;
    std::vector<int> sel; // the last one leads
    float x = -60, y = -80, zoom = 1;
    bool placed = false; float view[5] = {}; // where the form was put in the middle, and in how much room
    int mode = 0, lang = 0, embed = 0, snap = 1;
    int drag = D_NONE, edges = 0;
    float px = 0, py = 0; bool moved = false;
    std::vector<Start> start;
    int tool = -1; bool toolOut = false; float toolX = 0, toolY = 0;
    std::vector<Past> undo, redo;
    std::vector<Ops> log;  // what others changed since the oldest step
    std::vector<Team> team, teamRedo; bool history = false; // the same on every computer, see team_note
    std::vector<Said> feed; std::map<int, std::string> people; int follow = -1; // the others
    Presence me; std::vector<char> nick = std::vector<char>(48), invitation = std::vector<char>(256), relay = std::vector<char>(200), friendly = std::vector<char>(24); int reach = 0, byRelay = 0; // 0 this network, 1 everywhere, 2 this computer
    std::vector<char> text; int textOf = 0, textAt = 0; bool textFresh = false; // the box to type in after a double click
    int openColors = 1, openShape = 0, openMotion = 0, openMask = 0;
    std::string last, seen, saved, disk; float looked = 0; // disk: what the file said the last time
    float seenAt = 0;
    char find[64] = {};
    int over = 0; // the box things would drop into
    struct Guide { bool vertical; float at, a, b; };
    std::vector<Guide> guides;
    int aiTab = 0, askedPage = 0; float aiLooked = -10; std::vector<AiProgram> programs; std::string wishText, asked; // the dialog about AI
    std::string element; std::vector<char> elementName = std::vector<char>(60); // about to be kept
    std::string newer; // the version that is out, when it is newer than this one
    bool scripts = false; std::string out; // for the program around it, see mg_designer_wish
    std::string wish;    // what to do after unsaved changes are dealt with
    std::string incoming; bool mineNow = false, inside = false; // a form from the marketplace or the account, on its way in
    std::vector<char> code; std::string wrote, trouble, left; bool own = true, moved2 = false; int shown = 0; // the Write tab: its text, the form it stands for, and what went wrong
    std::string preview, event; float pw = 0, ph = 0; float grabW = 0, grabH = 0; bool sizing = false;
    std::vector<char> path = std::vector<char>(1024);
    bool saveAs = false;
    bool many = false; Project p; int page = 0, pageOf = 0; bool pageFresh = false; std::vector<char> pageName; // many: a project. Its open page is the form, the others are texts
    struct Steps { std::vector<Past> undo, redo; };
    std::map<std::string, Steps> steps; std::vector<int> trail; // what can be taken back on each page; trail: the way in the preview
};
std::map<std::string, Designer>& all() { static std::map<std::string, Designer> d; return d; }

bool picked(const Designer& d, int id) { return std::find(d.sel.begin(), d.sel.end(), id) != d.sel.end(); }
bool typing() { return g->focus && g->edit.id == g->focus; }
void clean(Designer& d, Form& f) { d.sel.erase(std::remove_if(d.sel.begin(), d.sel.end(), [&](int id) { return !f.find(id); }), d.sel.end()); }
std::string short_name(const Form& f) { size_t p = f.path.find_last_of("/\\"); return f.path.empty() ? "Not saved yet" : p == f.path.npos ? f.path : f.path.substr(p + 1); }

// ---- history --------------------------------------------------------------------------------

std::string changes_text(const Ops& ops);
void say(Designer& d, int id, const std::string& who, const std::string& what);
// Everybody keeps the steps of all. There is no message for "undo": whoever sees the form go back to how it was before a step knows that this step was taken back.
void team_note(Designer& d, Form& f, int id, const std::string& from, const std::string& to) {
    if (from == to || from.empty() || collab_state(f.name) == MG_COLLAB_OFF) return;
    for (size_t k = d.team.size(), n = 0; k-- > 0 && n < 40; n++) if (d.team[k].from == to) {
        while (d.team.size() > k) { d.teamRedo.push_back(d.team.back()); d.team.pop_back(); }
        return;
    }
    if (!d.teamRedo.empty() && d.teamRedo.back().from == from && d.teamRedo.back().to == to) { d.team.push_back(d.teamRedo.back()); d.teamRedo.pop_back(); return; }
    d.teamRedo.clear();
    Doc a, b;
    if (!doc_read(a, from) || !doc_read(b, to)) return;
    const std::string what = changes_text(doc_diff(a, b));
    if (!d.team.empty() && d.team.back().id == id && d.team.back().what == what && d.team.back().to == from && g->time - d.team.back().at < 1.2f) { d.team.back().to = to; d.team.back().at = g->time; return; } // one step for a whole drag
    d.team.push_back({id, d.people[id], what, from, to, g->time});
    if (d.team.size() > 200) d.team.erase(d.team.begin());
}
void commit(Designer& d, Form& f, bool now) {
    std::string t = form_text(f);
    if (t != d.seen) { d.seen = t; d.seenAt = g->time; g->animating = true; }
    if (t == d.last || (!now && (g->time - d.seenAt < .35f || g->down[0]))) return;
    if (!d.last.empty()) { d.undo.push_back({d.last, d.log.size()}); if (d.undo.size() > 200) d.undo.erase(d.undo.begin()); }
    d.redo.clear();
    const std::string was = d.last;
    d.last = t;
    team_note(d, f, collab_me(f.name), was, t);
}
void team_go(Designer& d, Form& f, const std::string& text) { // everybody goes along
    Doc doc;
    const std::string was = d.last;
    if (!doc_read(doc, text)) return;
    form_adopt(f, doc); clean(d, f);
    d.last = d.seen = form_text(f);
    if (d.last == was) return;
    d.undo.push_back({was, d.log.size()}); d.redo.clear();
    team_note(d, f, collab_me(f.name), was, d.last);
}
void team_undo(Designer& d, Form& f) {
    commit(d, f, true);
    if (d.team.empty()) return;
    const Team t = d.team.back();
    team_go(d, f, t.from);
    say(d, collab_me(f.name), "", "You took back: " + t.who + ", " + t.what);
}
void team_redo(Designer& d, Form& f) {
    commit(d, f, true);
    if (d.teamRedo.empty()) return;
    const Team t = d.teamRedo.back();
    team_go(d, f, t.to);
    say(d, collab_me(f.name), "", "You did again: " + t.who + ", " + t.what);
}
void restore(Designer& d, Form& f, const Past& p) { // your own steps only: what others did since then stays
    Doc doc;
    if (!doc_read(doc, p.text)) return;
    for (size_t k = p.at; k < d.log.size(); k++) doc_apply(doc, d.log[k]);
    form_adopt(f, doc);
    clean(d, f);
    d.last = d.seen = form_text(f);
}
void step(Designer& d, Form& f, std::vector<Past>& from, std::vector<Past>& to) {
    commit(d, f, true);
    while (!from.empty()) {
        const Past p = from.back();
        const std::string was = d.last;
        from.pop_back();
        restore(d, f, p);
        if (d.last == was) continue; // somebody else took it back already
        to.push_back({was, d.log.size()});
        team_note(d, f, collab_me(f.name), was, d.last);
        return;
    }
}
void undo_step(Designer& d, Form& f) { step(d, f, d.undo, d.redo); }
void redo_step(Designer& d, Form& f) { std::string t = form_text(f); if (t == d.last) step(d, f, d.redo, d.undo); }

std::string whole(Designer& d, Form& f) { // what is in the file
    if (!d.many) return form_text(f);
    d.p.pages[(size_t)d.page].text = form_text(f);
    return project_text(d.p);
}
std::string long_name(const Designer& d, const FormItem& i) { return d.many ? d.p.pages[(size_t)d.page].name + "/" + i.name : i.name; } // as the program knows it
void open_page(Designer& d, Form& f, int k) {
    if (!d.many || k < 0 || k >= (int)d.p.pages.size() || k == d.page) return;
    const bool shared = collab_state(f.name) != MG_COLLAB_OFF; // the others follow
    commit(d, f, true);
    d.p.pages[(size_t)d.page].text = form_text(f);
    if (shared) d.steps.clear(); else d.steps[d.p.pages[(size_t)d.page].name] = {d.undo, d.redo};
    std::string err;
    d.page = k;
    const int used = f.next;
    form_parse(f, d.p.pages[(size_t)k].text.c_str(), err);
    if (shared) { for (auto& i : f.items) { i.id += used; if (i.parent) i.parent += used; } f.next += used; } // other controls, also for what somebody did to the old ones a moment ago
    const auto was = d.steps.find(d.p.pages[(size_t)k].name);
    d.undo = was == d.steps.end() || shared ? std::vector<Past>() : was->second.undo; d.redo = was == d.steps.end() || shared ? std::vector<Past>() : was->second.redo;
    d.sel.clear(); d.log.clear();
    d.last = d.seen = form_text(f);
    d.placed = false; d.pw = 0;
}
void make_project(Designer& d, Form& f) { // the form becomes its first page
    if (d.many) return;
    d.p = Project();
    d.p.title = f.title;
    d.p.pages.push_back({"home", form_text(f)});
    d.many = true; d.page = 0; d.steps.clear(); d.trail.clear();
    f.path.clear(); // the file of the form stays as it is
    d.placed = false;
}
void add_page(Designer& d, Form& f, const std::string& name, const std::string& text) {
    make_project(d, f);
    if (d.p.pages.size() >= 100) { mg_notify(MG_WARNING, "Too many pages", "A project can have 100.", 4); return; }
    Form n;
    std::string err;
    if (!form_parse(n, text.c_str(), err)) return;
    if (n.theme.empty()) { n.theme = f.theme; n.palette = f.palette; } // pages belong together
    if (n.background.empty()) { n.background = f.background; n.backdrop = f.backdrop; n.shader = f.shader; }
    const std::string first = page_name(d.p, name, -1);
    d.p.pages.insert(d.p.pages.begin() + d.page + 1, Page{first, form_text(n)});
    if (d.p.start > d.page) d.p.start++;
    open_page(d, f, d.page + 1);
}
void each_page(Designer& d, Form& f, const std::function<bool(Form&)>& change) { // change: 1 = it did
    for (int k = 0; k < (int)d.p.pages.size(); k++) {
        if (k == d.page) { change(f); continue; }
        Form n;
        std::string err;
        if (form_parse(n, d.p.pages[(size_t)k].text.c_str(), err) && change(n)) { d.p.pages[(size_t)k].text = form_text(n); d.steps.erase(d.p.pages[(size_t)k].name); }
    }
}
void rename_page(Designer& d, Form& f, int k, const std::string& wanted) {
    const std::string was = d.p.pages[(size_t)k].name, now = page_name(d.p, wanted, k);
    if (was == now) return;
    d.p.pages[(size_t)k].name = now;
    auto it = d.steps.find(was);
    if (it != d.steps.end()) { d.steps[now] = it->second; d.steps.erase(was); }
    each_page(d, f, [&](Form& n) { bool any = false; for (auto& i : n.items) if (i.goes == was) { i.goes = now; any = true; } return any; });
}
void remove_page(Designer& d, Form& f, int k) {
    if (d.p.pages.size() < 2) return;
    if (k == d.page) open_page(d, f, k ? k - 1 : 1);
    d.steps.erase(d.p.pages[(size_t)k].name);
    d.p.pages.erase(d.p.pages.begin() + k);
    if (d.page > k) d.page--;
    if (d.p.start > k || d.p.start >= (int)d.p.pages.size()) d.p.start = std::max(0, d.p.start - 1);
    d.trail.clear();
}
void move_page(Designer& d, int k, int to) {
    if (to < 0 || to >= (int)d.p.pages.size()) return;
    std::swap(d.p.pages[(size_t)k], d.p.pages[(size_t)to]);
    for (int* at : {&d.page, &d.p.start}) *at = *at == k ? to : *at == to ? k : *at;
}
std::vector<FormProblem> problems(Designer& d, Form& f) {
    std::vector<FormProblem> o = form_problems(f);
    for (auto& i : f.items) if (!i.goes.empty() && i.goes != "back" && i.goes != "close" && i.goes.compare(0, 7, "http://") && i.goes.compare(0, 8, "https://") && (!d.many || d.p.find(i.goes) < 0)) o.push_back({i.id, i.name + " goes to \"" + i.goes.substr(0, 40) + "\", but there is no such page"});
    return o;
}
void begin(Designer& d, Form& f, const std::string& all, const std::string& path) {
    std::string err, text = all;
    if (is_project(all)) {
        Project p;
        if (!project_parse(p, all, err)) { mg_notify(MG_ERROR, "This project cannot be opened", err.c_str(), 6); return; }
        d.p = std::move(p);
        d.many = true; d.page = d.p.start;
        text = d.p.pages[(size_t)d.page].text;
    } else { Form test; if (form_parse(test, all.c_str(), err)) d.many = false; }
    d.steps.clear(); d.trail.clear();
    if (!form_parse(f, text.c_str(), err)) { mg_notify(MG_ERROR, "This form cannot be opened", err.c_str(), 6); return; }
    f.path = path;
    d.sel.clear(); d.undo.clear(); d.redo.clear(); d.log.clear();
    d.last = d.seen = form_text(f);
    d.saved = whole(d, f);
    d.disk.clear();
    d.placed = false; d.pw = 0;
}
void start_from(Designer& d, Form& f, const std::string& all) { // another form instead of this one. Inside an editor there is no question about saving, so undo brings the old one back
    const bool back = d.inside && !d.many && !is_project(all);
    const std::string was = form_text(f);
    begin(d, f, all, "");
    d.pen = 0;
    if (back && form_text(f) != was) d.undo.push_back({was, d.log.size()});
    d.saved = "";
}
bool open_path(Designer& d, Form& f, const std::string& path) {
    std::string t;
    if (!form_read(path.c_str(), t)) { mg_notify(MG_ERROR, "Cannot open the file", path.c_str(), 6); return false; }
    begin(d, f, t, path);
    d.disk = t;
    return true;
}
bool save_to(Designer& d, Form& f, std::string path) {
    if (path.empty()) return false;
    if (path.find_last_of('.') == path.npos || path.find_last_of('.') < path.find_last_of("/\\") + 1) path += ".megui";
    const std::string all = whole(d, f);
    if (!form_write(path.c_str(), all)) { mg_notify(MG_ERROR, "Cannot save", path.c_str(), 6); return false; }
    f.path = path;
    f.file = d.saved = d.disk = all;
    mg_notify(MG_SUCCESS, "Saved", short_name(f).c_str(), 2);
    return true;
}
void ask_path(Designer& d, const Form& f, bool save) { // for systems without a file dialog of their own
    d.saveAs = save;
    snprintf(d.path.data(), d.path.size(), "%s", f.path.empty() ? "form.megui" : f.path.c_str());
    mg_modal_open("designer path");
}
bool save(Designer& d, Form& f, bool as) {
    if (!f.path.empty() && !as) return save_to(d, f, f.path);
    if (has_file_dialog()) return save_to(d, f, file_dialog(true, "MeGUI form", "megui"));
    ask_path(d, f, true);
    return false;
}
void join(Designer& d, Form& f) { if (!mg_collab_join(f.name.c_str(), d.invitation.data(), d.nick.data())) mg_notify(MG_WARNING, "That is no invitation", mg_error(), 5); }
void act(Designer& d, Form& f, const std::string& wish) {
    if (wish == "join") { join(d, f); mg_modal_open("designer share"); return; }
    if (wish != "close" && collab_state(f.name) != MG_COLLAB_OFF) { mg_notify(MG_INFO, "You are working together", "Leave first, or the others would lose this form.", 5); return; }
    if (wish == "new") mg_modal_open("designer new");
    else if (wish == "take") { if (d.inside || !d.mineNow) start_from(d, f, d.incoming); else begin(d, f, d.incoming, ""); d.incoming.clear(); }
    else if (wish == "close") g->wantClose = true;
    else if (wish == "open") {
        if (!has_file_dialog()) { ask_path(d, f, false); return; }
        std::string p = file_dialog(false, "MeGUI form", "megui");
        if (!p.empty()) open_path(d, f, p);
    }
}
void ask(Designer& d, Form& f, const std::string& wish) { // looks after unsaved changes first
    if (whole(d, f) == d.saved) { act(d, f, wish); return; }
    d.wish = wish;
    mg_modal_open("designer unsaved");
}

// ---- editing --------------------------------------------------------------------------------------

void remove(Form& f, int id) {
    for (size_t k = 0; k < f.items.size();) { if (f.items[k].parent == id) { int c = f.items[k].id; remove(f, c); k = 0; } else k++; }
    f.items.erase(std::remove_if(f.items.begin(), f.items.end(), [&](const FormItem& i) { return i.id == id; }), f.items.end());
}
void remove_selected(Designer& d, Form& f) { for (int id : d.sel) if (f.find(id)) remove(f, id); d.sel.clear(); }
std::vector<int> outermost(Designer& d, Form& f) { // without what is inside another selected one
    std::vector<int> o;
    for (int id : d.sel) { FormItem* i = f.find(id); bool in = !i; for (int k : d.sel) in = in || (k != id && f.inside(i->parent, k)); if (!in) o.push_back(id); }
    return o;
}
std::string copy_text(Designer& d, Form& f) {
    Form c;
    std::vector<int> tops = outermost(d, f);
    for (auto& i : f.items) for (int t : tops) if (f.inside(i.id, t)) { c.items.push_back(i); if (i.id == t) { c.items.back().parent = 0; c.items.back().page = 0; } }
    return tops.empty() ? "" : form_text(c);
}
void paste(Designer& d, Form& f, const std::string& text) {
    Form c;
    std::string err;
    std::string left;
    if (text.empty() || (!form_parse(c, text.c_str(), err) && !form_from_code(c, text, err, left))) return; // a form, or code that makes one
    int parent = 0, page = 0;
    if (!d.sel.empty()) if (FormItem* i = f.find(d.sel.back())) { FormItem* b = FORM_KINDS[i->kind].box ? i : f.find(i->parent); if (b) { parent = b->id; page = (int)b->num[0]; } }
    d.sel.clear();
    d.sel = form_insert(f, c, parent, page, 16, 16);
}
Rect box_of(const FormItem& i) { return form_box(i); }
void insert_below(Designer& d, Form& f, const Form& c) { // under everything that is there; the form grows when it has to
    float y = 0;
    for (auto& i : f.items) if (!i.parent) y = std::max(y, box_of(i).b() + M(MG_METRIC_GAP));
    d.sel = form_insert(f, c, 0, 0, 0, roundf(y));
    f.w = std::max(f.w, c.w); f.h = std::max(f.h, roundf(y) + c.h);
    d.mode = 0; d.placed = false;
}
void align(Designer& d, Form& f, int how) {
    if (d.sel.empty()) return;
    FormItem* lead = f.find(d.sel.back());
    if (!lead) return;
    Rect to = box_of(*lead);
    if (d.sel.size() == 1) { // alone it moves in what it is in
        FormItem* p = f.find(lead->parent);
        to = {0, 0, p ? p->inner.w : f.w, p ? p->shown.b() - p->inner.y - (p->kind == F_CARD ? M(MG_METRIC_PADDING) : 0) : f.h};
        if (how >= 6) return;
    }
    if (how >= 8) { // the same space between
        std::vector<FormItem*> v;
        for (int id : d.sel) if (FormItem* i = f.find(id)) if (i->parent == lead->parent && !i->locked) v.push_back(i);
        if (v.size() < 3) return;
        const bool across = how == 8;
        std::sort(v.begin(), v.end(), [&](FormItem* a, FormItem* b) { return across ? a->x < b->x : a->y < b->y; });
        float used = 0;
        for (auto* i : v) used += across ? i->w : box_of(*i).h;
        const Rect a = box_of(*v.front()), b = box_of(*v.back());
        const float gap = ((across ? b.r() - a.x : b.b() - a.y) - used) / (float)(v.size() - 1);
        float at = across ? a.x : a.y;
        for (auto* i : v) { (across ? i->x : i->y) = roundf(at); at += (across ? i->w : box_of(*i).h) + gap; }
        return;
    }
    for (int id : d.sel) if (FormItem* i = f.find(id)) {
        if (i->locked || (d.sel.size() > 1 && (i == lead || i->parent != lead->parent))) continue;
        const float h = box_of(*i).h;
        if (how == 0) i->x = to.x;
        if (how == 1) i->x = roundf(to.cx() - i->w * .5f);
        if (how == 2) i->x = to.r() - i->w;
        if (how == 3) i->y = to.y;
        if (how == 4) i->y = roundf(to.cy() - h * .5f);
        if (how == 5) i->y = roundf(to.b() - h);
        if (how == 6) i->w = to.w;
        if (how == 7 && FORM_KINDS[i->kind].tall) i->h = to.h;
    }
}
void reorder(Designer& d, Form& f, bool front) {
    std::vector<FormItem> a, b;
    for (auto& i : f.items) (picked(d, i.id) ? a : b).push_back(i);
    auto &first = front ? b : a, &second = front ? a : b;
    first.insert(first.end(), second.begin(), second.end());
    f.items = first;
}

const float CARD_HEAD = 44; // from the top of a card with a title to what is inside
void wrap_in_card(Designer& d, Form& f) {
    std::vector<int> v;
    const std::vector<int> tops = outermost(d, f);
    const FormItem* lead = tops.empty() ? nullptr : f.find(tops.back());
    if (!lead) return;
    const int parent = lead->parent, page = lead->page;
    float x = 1e9f, y = 1e9f, x2 = -1e9f, y2 = -1e9f;
    for (int id : tops) if (FormItem* i = f.find(id)) if (i->parent == parent) { const Rect r = box_of(*i); v.push_back(id); x = std::min(x, r.x); y = std::min(y, r.y); x2 = std::max(x2, r.r()); y2 = std::max(y2, r.b()); }
    const float p = M(MG_METRIC_PADDING);
    FormItem c = form_add(f, F_CARD, parent, x - p, y - CARD_HEAD); // a copy: the list moves below
    f.items.pop_back();
    c.page = page; c.w = x2 - x + 2 * p; c.h = y2 - y + CARD_HEAD + p; c.text = "Group";
    size_t at = f.items.size();
    for (size_t k = 0; k < f.items.size(); k++) if (std::find(v.begin(), v.end(), f.items[k].id) != v.end()) { FormItem& i = f.items[k]; at = std::min(at, k); i.parent = c.id; i.page = 0; i.x -= x; i.y -= y; }
    f.items.insert(f.items.begin() + (long)at, c);
    d.sel = {c.id};
}
void unwrap(Designer& d, Form& f) { // the other way
    const std::vector<int> was = d.sel;
    for (int id : was) {
        const FormItem* c = f.find(id);
        if (!c || c->kind != F_CARD) continue;
        const FormItem card = *c;
        const float dx = card.x + (card.shown.w > 0 ? card.inner.x - card.shown.x : M(MG_METRIC_PADDING)), dy = card.y + (card.shown.w > 0 ? card.inner.y - card.shown.y : CARD_HEAD);
        d.sel.erase(std::find(d.sel.begin(), d.sel.end(), id));
        for (auto& i : f.items) if (i.parent == id) { i.parent = card.parent; i.page = card.page; i.x = roundf(i.x + dx); i.y = roundf(i.y + dy); d.sel.push_back(i.id); }
        remove(f, id);
    }
}
void lock(Designer& d, Form& f) { FormItem* a = d.sel.empty() ? nullptr : f.find(d.sel.back()); if (!a) return; const bool to = !a->locked; for (int id : d.sel) if (FormItem* i = f.find(id)) i->locked = to; }

// ---- canvas -------------------------------------------------------------------------------------------

struct Themed { // draws with the theme of the form, whatever the designer looks like
    Theme old;
    explicit Themed(const Form& f) : old(g->th) { form_own(f); for (int k = 0; !f.theme.empty() && k < mg_theme_count(); k++) if (f.theme == mg_theme_name(k)) g->th = theme_at(k); style_theme(f.look, true); if (!f.glass.empty()) glass_look(f.glass.c_str(), g->th); }
    ~Themed() { g->th = old; }
};
float head_h(const Form& f) { return f.titlebar ? M(MG_METRIC_HEADER_HEIGHT) : 0; }
void frame_of(const Form& f, const Rect& r) { // the window around a form; r is the whole window
    const float rd = M(MG_METRIC_WINDOW_RADIUS);
    shadow({r.x, r.y + 6, r.w, r.h}, rd, f.look.shadow > 0 ? 14 + f.look.shadow * .4f : 26, fade(T(MG_COL_SHADOW), .7f), f.look.opacity < 100);
    Col bg = T(MG_COL_WINDOW), back = T(MG_COL_BACKGROUND);
    bg = mix(back, bg, bg.a); bg.a = 1;
    panel(r, rd, bg, T(MG_COL_BORDER));
    if (!f.background.empty()) effect(f.background.c_str(), r.inset(1), rd, clampf(f.backdrop, 0, 100) / 100);
    if (!f.titlebar) return;
    const float h = head_h(f), p = M(MG_METRIC_PADDING);
    text_fit(r.x + p, r.y + h * .5f, r.w - 90, fsz() + 1.5f, 1, T(MG_COL_TEXT), f.title.c_str());
    icon("minus", r.r() - 52, r.y + h * .5f, 15, T(MG_COL_TEXT_DIM));
    icon("x", r.r() - 22, r.y + h * .5f, 15, T(MG_COL_TEXT_DIM));
    rect({r.x + 1, r.y + h - 1, r.w - 2, 1}, 0, T(MG_COL_BORDER));
}
Rect live_box(const Designer& d, const Form& f, const FormItem& i);
int pick(Form& f, int parent, float mx, float my, const Designer* skip = nullptr, bool boxes = false) {
    for (size_t k = f.items.size(); k-- > 0;) {
        FormItem& i = f.items[k];
        float x = mx, y = my;
        if (i.parent == parent && i.shown.w > 0) turn_point(i.turned, i.shown.cx(), i.shown.cy(), x, y);
        if (i.parent != parent || i.shown.w <= 0 || !i.shown.has(x, y) || (skip && picked(*skip, i.id))) continue;
        if (FORM_KINDS[i.kind].box) { int c = pick(f, i.id, x, y, skip, boxes); return c ? c : i.id; }
        if (!boxes) return i.id;
    }
    return 0;
}
void snap_line(Designer& d, bool vertical, const std::vector<float>& mine, const std::vector<std::array<float, 3>>& theirs, float a, float b, float& move) {
    if (g->mods & 4) return; // Alt: free
    const float reach = 5 / g->cz;
    float best = reach, at = 0; bool found = false; std::array<float, 3> hit{};
    for (float m : mine) for (auto& t : theirs) { float k = t[0] - (m + move); if (fabsf(k) < fabsf(best) - .01f || (!found && fabsf(k) <= reach)) { best = k; at = t[0]; hit = t; found = true; } }
    if (found) { move += best; d.guides.push_back({vertical, at, std::min(a, hit[1]), std::max(b, hit[2])}); }
    else if (d.snap && !mine.empty()) move = roundf((mine[0] + move) / 8) * 8 - mine[0];
}
void lines_of(Designer& d, Form& f, int parent, bool vertical, std::vector<std::array<float, 3>>& out) { // what edges and centers can stick to, relative to the parent
    FormItem* p = f.find(parent);
    const float ox = p ? p->inner.x : 0, oy = p ? p->inner.y : 0;
    const float w = p ? p->inner.w : f.w, h = p ? p->shown.b() - p->inner.y - 14 : f.h;
    if (vertical) for (float k : {0.f, w * .5f, w}) out.push_back({k, 0, h}); else for (float k : {0.f, h * .5f, h}) out.push_back({k, 0, w});
    (void)ox; (void)oy;
    for (auto& i : f.items) if (i.parent == parent && !picked(d, i.id) && i.shown.w > 0) {
        const Rect r = live_box(d, f, i);
        if (vertical) for (float k : {r.x, r.cx(), r.r()}) out.push_back({k, r.y, r.b()}); else for (float k : {r.y, r.cy(), r.b()}) out.push_back({k, r.x, r.r()});
    }
}
std::string* text_of(FormItem& i) { const std::string p = std::string(" ") + FORM_KINDS[i.kind].props + " "; return p.find(" text ") != p.npos ? &i.text : p.find(" items ") != p.npos ? &i.items : nullptr; }
void drop(Designer& d, Form& f, float ox, float oy) { // into the card or tab under the mouse
    for (int id : outermost(d, f)) {
        if (f.find(id)->locked) continue;
        const int to = pick(f, 0, g->mx, g->my, &d, true);
        FormItem *i = f.find(id), *b = f.find(to);
        if (!i || i->parent == to || (b && f.inside(b->id, id))) continue;
        FormItem* p = f.find(i->parent);
        const float ax = i->x + (p ? p->inner.x : ox), ay = i->y + (p ? p->inner.y : oy);
        i->parent = to; i->page = b && b->kind == F_TABS ? (int)b->num[0] : 0;
        i->x = roundf(ax - (b ? b->inner.x : ox)); i->y = roundf(ay - (b ? b->inner.y : oy));
    }
}
const int TOOL_OWN = 1000; // the tools from here on are elements somebody made
struct ToolLook { std::string title; float w, h; };
ToolLook tool_look(int tool);
ToolLook tool_look(int tool) {
    if (tool < TOOL_OWN) return {FORM_KINDS[tool].title, FORM_KINDS[tool].w, FORM_KINDS[tool].h};
    const auto own = own_elements();
    Form c; std::string err;
    if (tool - TOOL_OWN >= (int)own.size() || !form_parse(c, own[(size_t)(tool - TOOL_OWN)].text.c_str(), err)) return {"", 100, 30};
    ToolLook o{own[(size_t)(tool - TOOL_OWN)].name, 0, 0};
    for (auto& i : c.items) if (!i.parent) { const Rect r = form_box(i); o.w = std::max(o.w, r.r()); o.h = std::max(o.h, r.b()); }
    return o;
}
void add_at(Designer& d, Form& f, int kind, float ox, float oy, bool centered) { // at the mouse, or in the middle of the form
    const ToolLook k = tool_look(kind);
    const int to = centered ? 0 : pick(f, 0, g->mx, g->my, nullptr, true);
    FormItem* b = f.find(to);
    float x = centered ? 16 : g->mx - (b ? b->inner.x : ox) - k.w * .5f, y = centered ? 16 : g->my - (b ? b->inner.y : oy) - 14;
    const int page = b && b->kind == F_TABS ? (int)b->num[0] : 0;
    if (centered) for (bool hit = true; hit && y < f.h - 20;) { // the first free place
        hit = false;
        for (auto& i : f.items) if (!i.parent) { Rect r = box_of(i); if (x < r.r() && r.x < x + k.w && y < r.b() && r.y < y + std::max(k.h, 30.f)) { y = r.b() + 10; hit = true; } }
    }
    if (d.snap) { x = roundf(x / 8) * 8; y = roundf(y / 8) * 8; }
    if (kind >= TOOL_OWN) {
        const auto own = own_elements();
        Form c; std::string err;
        if (kind - TOOL_OWN < (int)own.size() && form_parse(c, own[(size_t)(kind - TOOL_OWN)].text.c_str(), err)) d.sel = form_insert(f, c, to, page, roundf(x), roundf(y));
        return;
    }
    FormItem& i = form_add(f, kind, to, roundf(x), roundf(y));
    i.page = page;
    d.sel = {i.id};
}
void keep_element(Designer& d, Form& f) { // what is selected, moved to the corner
    Form c; std::string err;
    if (!form_parse(c, copy_text(d, f).c_str(), err) || c.items.empty()) return;
    float x = 1e9f, y = 1e9f;
    for (auto& i : c.items) if (!i.parent) { x = std::min(x, i.x); y = std::min(y, i.y); }
    for (auto& i : c.items) if (!i.parent) { i.x -= x; i.y -= y; }
    d.element = form_text(c);
    snprintf(d.elementName.data(), d.elementName.size(), "%s", c.items[0].text.substr(0, 40).c_str());
    mg_popup_close();
    mg_modal_open("designer element");
}
Rect handle_at(const Rect& r, int e, float s) {
    const float x = e & ANCHOR_LEFT ? r.x : e & ANCHOR_RIGHT ? r.r() : r.cx(), y = e & ANCHOR_TOP ? r.y : e & ANCHOR_BOTTOM ? r.b() : r.cy();
    return {x - s, y - s, 2 * s, 2 * s};
}

// ---- the others -------------------------------------------------------------------------------------------

std::string names_of(const std::vector<std::string>& v) { return v.empty() ? "" : v.size() == 1 ? v[0] : std::to_string(v.size()) + " controls"; }
std::string changes_text(const Ops& ops) { // what somebody did, in a few words
    std::string what;
    std::vector<std::string> who;
    for (auto& o : ops) {
        std::string w;
        if (o.kind == Op::Add) w = "Added";
        else if (o.kind == Op::Remove) w = "Deleted";
        else if (o.kind == Op::Rename) { if (ops.size() == 1) return "Renamed " + o.name + " to " + o.value; continue; }
        else if (o.kind == Op::Head) return o.key == "opacity" ? "Changed the opacity of the form" : o.key == "background" ? "Changed the background" : o.key == "size" ? "Resized the form" : "Changed the form";
        else if (o.kind == Op::Set) {
            w = o.key == "at" || o.key == "in" || o.key == "page" ? "Moved" : o.key == "size" ? "Resized" : "Changed";
            for (const char* k : FORM_STYLE_KEYS) if (o.key == k) w = "Styled";
        } else continue;
        if (what.empty()) what = w;
        else if (what != w) what = (what == "Moved" && w == "Resized") || (what == "Resized" && w == "Moved") ? "Resized" : what == "Added" || what == "Deleted" ? what : "Changed";
        if (o.kind == Op::Set && o.key == "anim") what = "Animated";
        if (std::find(who.begin(), who.end(), o.name) == who.end()) who.push_back(o.name);
    }
    return what.empty() ? "Changed the order" : what + " " + names_of(who);
}
void say(Designer& d, int id, const std::string& who, const std::string& what) {
    if (!d.feed.empty() && d.feed.back().id == id && d.feed.back().what == what) { d.feed.back().at = g->time; return; } // one line for a whole drag
    d.feed.push_back({id, who, what, g->time});
    if (d.feed.size() > 60) d.feed.erase(d.feed.begin());
}
void hear(Designer& d, Form& f) { // what came in since the last frame
    CollabNews n = collab_news(f.name);
    if (n.fresh) { d.sel.clear(); d.undo.clear(); d.redo.clear(); d.log.clear(); d.team.clear(); d.teamRedo.clear(); d.last = d.seen = form_text(f); d.saved.clear(); d.placed = false; d.drag = D_NONE; d.pw = 0; }
    for (auto& m : collab_members(f.name)) d.people[m.id] = m.name;
    if (!n.changes.empty() && !n.fresh) {
        for (auto& c : n.changes) { // each is a step of the team
            Doc doc;
            if (d.last.empty() || !doc_read(doc, d.last)) break;
            doc_apply(doc, c.ops);
            const std::string to = doc_text(doc);
            team_note(d, f, c.author, d.last, to);
            d.last = to;
        }
        for (std::string* t : {&d.seen}) { // not a step of yours
            Doc doc;
            if (t->empty() || !doc_read(doc, *t)) continue;
            for (auto& c : n.changes) doc_apply(doc, c.ops);
            *t = doc_text(doc);
        }
        if (!d.undo.empty() || !d.redo.empty()) for (auto& c : n.changes) d.log.push_back(c.ops);
        clean(d, f);
    }
    const int me = collab_me(f.name);
    for (auto& c : n.changes) if (c.author != me) say(d, c.author, d.people[c.author], changes_text(c.ops));
    for (auto& l : n.lines) { say(d, l.id, "", l.text); mg_notify(MG_INFO, l.text.c_str(), "", 4); }
    if (collab_state(f.name) == MG_COLLAB_OFF) d.follow = -1;
}
std::string merged(const std::string& base, const std::string& theirs, const std::string& mine) { // theirs and mine both started from base
    Doc a, b, c;
    if (!doc_read(a, base) || !doc_read(b, theirs) || !doc_read(c, mine)) return "";
    Ops ops = doc_diff(a, b);
    Names moved;
    doc_merge(c, ops, moved);
    return doc_text(c);
}
void watch(Designer& d, Form& f) { // another program changed the file, for example an AI. What you did stays, and this is one step that can be taken back
    if (f.path.empty() || d.drag != D_NONE || g->down[0] || typing() || (g->time >= d.looked && g->time - d.looked < .5f)) return;
    d.looked = g->time;
    std::string s, err;
    if (!form_read(f.path.c_str(), s) || s == d.saved || s == d.disk) return;
    const bool first = d.disk.empty() && d.saved.empty();
    d.disk = s;
    Project next, base;
    const bool many = is_project(s);
    Form test;
    if (first || (many ? !project_parse(next, s, err) : !form_parse(test, s.c_str(), err))) return; // half written, or wrong
    const bool mine = whole(d, f) != d.saved;
    if (many != d.many || (many && !project_parse(base, d.saved, err))) {
        if (mine) { mg_notify(MG_WARNING, "The file changed", "Another program changed it, and you have changes that are not saved. Save under another name to keep both.", 8); return; }
        begin(d, f, s, f.path);
        mg_notify(MG_INFO, "The file changed", "This is what another program made of it.", 4);
        return;
    }
    commit(d, f, true);
    std::string now = form_text(f);
    if (many) {
        const std::string here = d.p.pages[(size_t)d.page].name;
        d.p.pages[(size_t)d.page].text = now;
        for (auto& q : next.pages) {
            const int own = d.p.find(q.name), was = base.find(q.name);
            if (own < 0) { if (was < 0) d.p.pages.push_back(q); continue; }
            if (was < 0 || q.text == base.pages[(size_t)was].text) continue;
            const std::string t = merged(base.pages[(size_t)was].text, q.text, d.p.pages[(size_t)own].text);
            if (!t.empty()) { d.p.pages[(size_t)own].text = t; if (own != d.page) d.steps.erase(q.name); else now = t; }
        }
        for (auto& q : base.pages) { const int own = d.p.find(q.name); if (next.find(q.name) < 0 && own >= 0 && d.p.pages[(size_t)own].text == q.text && q.name != here && d.p.pages.size() > 1) d.p.pages.erase(d.p.pages.begin() + own); } // deleted, and you did not touch it
        d.page = std::max(0, d.p.find(here));
        if (next.title != base.title) d.p.title = next.title;
        if (next.change != base.change) d.p.change = next.change;
        const std::string start = next.pages[(size_t)next.start].name;
        d.p.start = std::max(0, d.p.find(start != base.pages[(size_t)base.start].name || d.p.start >= (int)d.p.pages.size() ? start : d.p.pages[(size_t)d.p.start].name));
        d.trail.clear();
    } else now = merged(d.saved, s, now);
    Doc doc;
    if (!now.empty() && doc_read(doc, now)) { form_adopt(f, doc); clean(d, f); }
    d.saved = s;
    f.file = s;
    mg_notify(MG_INFO, "Changed by another program", mine ? "Your own changes are still there." : "Ctrl+Z takes it back.", 3);
}
void assisted(Designer& d, Form& f) { // the answer of the AI with your key. What you did meanwhile stays
    std::string before, now, err;
    if (d.asked != f.name) return;
    if (assist_busy()) g->animating = true;
    if (d.drag != D_NONE || g->down[0] || !assist_done(before, now, err)) return;
    d.asked.clear();
    if (err.empty() && d.many && d.askedPage != d.page) err = "You are on another page now. Go back and ask again";
    Doc doc;
    commit(d, f, true);
    if (err.empty()) { const std::string t = merged(before, now, form_text(f)); if (t.empty() || !doc_read(doc, t)) err = "The answer does not fit your form any more"; }
    if (!err.empty()) { mg_notify(MG_ERROR, "Nothing was changed", err.c_str(), 9); return; }
    form_adopt(f, doc); clean(d, f);
    commit(d, f, true);
    d.wishText.clear();
    mg_notify(MG_SUCCESS, "Your form was changed", "Ctrl+Z takes it back.", 4);
}
std::string doing(const Designer& d, Form& f) { // what the others read about you
    std::vector<std::string> v;
    for (int id : d.sel) if (FormItem* i = f.find(id)) v.push_back(i->name);
    if (d.mode == 1 && typing()) return "Writing code";
    if (d.mode == 2) return "Trying the preview";
    if (d.mode == 3) return "Reading the code";
    if (d.mode == 4 && d.a.playing) return "Watching " + d.a.clip;
    if (d.mode == 4 && !d.drag) return v.empty() ? "Animating" : "Animating " + names_of(v);
    if (d.tool >= 0) return "Adding: " + tool_look(d.tool).title;
    if (d.drag == D_FORM) return "Resizing the form";
    if (d.drag == D_MOVE && d.moved) return "Moving " + names_of(v);
    if (d.drag == D_SIZE && d.moved) return "Resizing " + names_of(v);
    if (typing() || (g->active && !d.drag && !d.me.pointer)) return v.empty() ? "Changing the form" : "Editing " + names_of(v);
    return v.empty() ? "Looking around" : "Has " + names_of(v) + " selected";
}
void others(Form& f, float ox, float oy, float s) { // what they have selected, and where their mouse is
    const int me = collab_me(f.name);
    auto tag = [&](float x, float y, const std::string& t, const Col& c) {
        const float fs = 11.5f * s, w = text_w(t.c_str(), nullptr, fs, 1) + 12 * s;
        rect({x, y, w, 18 * s}, 5 * s, c); text_center({x, y, w, 18 * s}, fs, 1, {1, 1, 1, 1}, t.c_str());
    };
    auto& all = collab_members(f.name);
    for (auto& m : all) if (m.id != me) {
        const Col c = member_color(m.id);
        bool first = true;
        for (auto& n : m.at.picked) if (FormItem* i = f.find(n.c_str())) if (i->shown.w > 0) {
            const Rect q{i->shown.x - 3 * s, i->shown.y - 3 * s, i->shown.w + 6 * s, i->shown.h + 6 * s};
            border(q, 6, 2 * s, c);
            if (first) tag(q.x, q.y - 19 * s, m.name + (m.at.doing.empty() || m.at.doing.find(" selected") != std::string::npos ? "" : ": " + m.at.doing), c);
            first = false;
        }
    }
    for (auto& m : all) if (m.id != me) {
        if (!m.at.pointer) { m.placed = false; continue; }
        const float k = m.placed ? 1 - expf(-g->dt * 18) : 1; // smooth, although it only comes a few times a second
        m.x += (m.at.x - m.x) * k; m.y += (m.at.y - m.y) * k; m.placed = true;
        const Col c = member_color(m.id);
        const float x = ox + m.x, y = oy + m.y;
        icon("cursor", x + 8 * s, y + 9 * s, 22 * s, {1, 1, 1, .9f}); icon("cursor", x + 8 * s, y + 9 * s, 19 * s, c);
        tag(x + 16 * s, y + 18 * s, m.name, c);
    }
}

#include "creator.h"

void to_world(const FormItem& i, float& x, float& y) { // where a point of a turned control is seen
    const float a = i.turned.angle * PI / 180, dx = (x - i.shown.cx()) * i.turned.sx, dy = (y - i.shown.cy()) * i.turned.sy;
    x = i.shown.cx() + dx * cosf(a) - dy * sinf(a); y = i.shown.cy() + dx * sinf(a) + dy * cosf(a);
}
void around(const FormItem& i, float out, float radius, float t, const Col& c) {
    const Rect r{i.shown.x - out, i.shown.y - out, i.shown.w + 2 * out, i.shown.h + 2 * out};
    if (!turned(i)) { border(r, radius, t, c); return; }
    float x[4] = {r.x, r.r(), r.r(), r.x}, y[4] = {r.y, r.y, r.b(), r.b()};
    for (int k = 0; k < 4; k++) to_world(i, x[k], y[k]);
    for (int k = 0; k < 4; k++) line(x[k], y[k], x[(k + 1) % 4], y[(k + 1) % 4], t, c);
}
Rect turn_grip(const FormItem& i, float s) { // the handle that turns it, above its top
    float x = i.shown.cx(), y = i.shown.y;
    to_world(i, x, y);
    const float a = i.turned.angle * PI / 180;
    x += sinf(a) * 22 * s; y -= cosf(a) * 22 * s;
    return {x - 7 * s, y - 7 * s, 14 * s, 14 * s};
}

void canvas(Designer& d, Form& f, const Rect& area) {
    const float p = M(MG_METRIC_PADDING);
    if (d.placed && (d.view[3] != area.w || d.view[4] != area.h)) { // the window got another size: stay in the middle, unless somebody moved the view
        if (d.view[0] == d.x && d.view[1] == d.y && d.view[2] == d.zoom) d.placed = false;
        d.view[3] = area.w; d.view[4] = area.h;
    }
    if (!d.placed) { // the whole form in the middle
        d.placed = true;
        const float w = f.w + 2 * p + 40, h = f.h + 2 * p + head_h(f) + 40;
        d.zoom = 1;
        while (d.zoom > .3f && (w * d.zoom > area.w || h * d.zoom > area.h)) d.zoom *= powf(2, -.125f);
        d.x = f.w * .5f - area.w / d.zoom * .5f;
        d.y = (f.h - head_h(f)) * .5f - area.h / d.zoom * .5f;
        const float v[5] = {d.x, d.y, d.zoom, area.w, area.h};
        memcpy(d.view, v, sizeof v);
    }
    for (auto& m : collab_members(f.name)) if (m.id == d.follow && m.at.pointer) { // keeps the mouse of somebody in sight
        if ((g->pressed[0] || g->pressed[2] || g->wheel != 0) && area.has(g->mx, g->my)) { d.follow = -1; break; }
        const float w = area.w / d.zoom, h = area.h / d.zoom, k = 1 - expf(-g->dt * 6);
        d.x += (m.at.x - w * .5f - d.x) * k; d.y += (m.at.y - h * .5f - d.y) * k;
    }
    lay_push(Flow::V, area, 0);
    mg_canvas_begin("canvas", area.h, &d.x, &d.y, &d.zoom);
    float ox, oy;
    mg_canvas_point(0, 0, &ox, &oy);
    const Rect win{ox - p, oy - p - head_h(f), f.w + 2 * p, f.h + 2 * p + head_h(f)};
    {
        Themed use(f);
        const float solid = g->alpha;
        g->alpha *= std::max(.12f, clampf(f.look.opacity, 0, 100) / 100); // never so faint that it cannot be found again
        frame_of(f, win);
        if (d.snap && g->cz > .7f) { // only the dots one can see: a form can be 10000 wide
            const Rect see = intersect(g->clips.back(), {ox, oy, f.w, f.h});
            const Col dot = fade(T(MG_COL_TEXT), .13f);
            if (see.w > 0 && see.h > 0) for (int x = (int)((see.x - ox) / 16); x * 16 <= see.r() - ox; x++) for (int y = (int)((see.y - oy) / 16); y * 16 <= see.b() - oy; y++) rect({ox + (float)x * 16 - .5f, oy + (float)y * 16 - .5f, 1, 1}, 0, dot);
        }
        const bool block = g->block, plain = g->plain;
        const size_t foc = g->focusOrder.size();
        const float wheel = g->wheel;
        g->block = g->plain = true; g->wheel = 0;
        lay_push(Flow::V, {ox, oy, f.w, f.h}, M(MG_METRIC_GAP));
        form_draw(f, {ox, oy, f.w, f.h}, view_of(d, f));
        lay_pop();
        g->alpha = solid;
        g->block = block; g->plain = plain; g->wheel = wheel;
        g->focusOrder.resize(std::min(foc, g->focusOrder.size()));
    }
    const float s = 1 / g->cz; // one pixel of the screen
    const Col ac = T(MG_COL_ACCENT);
    const Rect view = g->clips.back();
    const u64 id = hash_id("surface");
    d.guides.clear();

    // the form's own edges
    const Rect grip{win.r() - 6 * s, win.b() - 6 * s, 14 * s, 14 * s};
    const bool overGrip = !d.drag && grip.has(g->mx, g->my);
    int edges = 0;
    FormItem* lead = d.sel.size() == 1 ? f.find(d.sel[0]) : nullptr;
    const int HANDLES[] = {ANCHOR_LEFT | ANCHOR_TOP, ANCHOR_RIGHT | ANCHOR_TOP, ANCHOR_LEFT | ANCHOR_BOTTOM, ANCHOR_RIGHT | ANCHOR_BOTTOM, ANCHOR_LEFT, ANCHOR_RIGHT, ANCHOR_TOP, ANCHOR_BOTTOM};
    auto usable = [&](const FormItem& i, int e) { return FORM_KINDS[i.kind].tall || !(e & (ANCHOR_TOP | ANCHOR_BOTTOM)); };
    if (lead && lead->locked) lead = nullptr;
    auto grip_of = [&](const FormItem& i, int e, float size) { const Rect q = handle_at(i.shown, e, 0); float x = q.x, y = q.y; to_world(i, x, y); return Rect{x - size, y - size, 2 * size, 2 * size}; };
    if (lead && lead->shown.w > 0 && !d.drag && !d.pen) for (int e : HANDLES) if (!edges && usable(*lead, e) && grip_of(*lead, e, 6 * s).has(g->mx, g->my)) edges = e;
    const bool turns = lead && lead->shown.w > 0 && !d.drag && !d.pen && !edges && turn_grip(*lead, s).has(g->mx, g->my);
    int under = pick(f, 0, g->mx, g->my);
    const bool animates = d.mode == ANIMATE, keyed = animates && (d.a.autokey || d.a.rec);
    std::vector<Start> base;
    if (keyed) for (int k : d.sel) if (FormItem* i = f.find(k)) base.push_back({k, {i->x, i->y, i->w, i->h}});

    const bool free = g->active == 0;
    Hit h = hit(id, view, false);
    const bool inked = pen(d, f, ox, oy, s, h, free && (h.held || h.click));
    if (!inked && (h.held || h.click) && free && g->pressed[0]) {
        const bool dot = !edges && !turns && !picked(d, under) && path_hit(d, f, s); // on the control itself the control is meant
        if (dot) under = d.sel.back();
        d.px = g->mx; d.py = g->my; d.moved = false; d.start.clear();
        if (edges) { d.drag = D_SIZE; d.edges = edges; d.start.push_back({lead->id, live_box(d, f, *lead)}); }
        else if (turns) { d.drag = D_TURN; d.start.push_back({lead->id, live_box(d, f, *lead)}); d.turnFrom = atan2f(g->my - lead->shown.cy(), g->mx - lead->shown.cx()); d.turnBy = 0; d.turnWas = keyed ? pose_of(d, f, *lead).turn : lead->look.turn; }
        else if (overGrip) { d.drag = D_FORM; d.start.push_back({0, {0, 0, f.w, f.h}}); }
        else if (under) {
            FormItem* u = f.find(under);
            if (g->mods & 3) { if (picked(d, under)) d.sel.erase(std::find(d.sel.begin(), d.sel.end(), under)); else d.sel.push_back(under); }
            else if (!picked(d, under)) d.sel = {under};
            else { d.sel.erase(std::find(d.sel.begin(), d.sel.end(), under)); d.sel.push_back(under); }
            if (u->kind == F_TABS && g->my < u->shown.y + 32) { const int n = (int)form_lines(u->items).size(); if (n) u->num[0] = clampf(floorf((g->mx - u->shown.x) / u->shown.w * n), 0, (float)n - 1); }
            if (picked(d, under)) { d.drag = D_MOVE; for (int k : outermost(d, f)) if (!f.find(k)->locked) d.start.push_back({k, live_box(d, f, *f.find(k))}); if (d.a.rec == 1 && animates && !d.start.empty()) record_start(d, f); if (animates) d.a.playing = false; }
            if (g->dbl && !dot && !(g->mods & 3) && text_of(*u)) { d.textOf = under; d.textFresh = true; d.drag = D_NONE; mg_popup_open("designer text"); }
        } else { if (!(g->mods & 3)) d.sel.clear(); d.drag = D_BOX; }
    }
    if (h.hover && g->pressed[1] && under) { if (!picked(d, under)) d.sel = {under}; }
    if (h.hover && g->pressed[1]) mg_popup_open("designer menu");
    const float mx = g->mx - d.px, my = g->my - d.py;
    if (d.drag && (fabsf(mx) + fabsf(my)) * g->cz > 3) d.moved = true;
    d.over = 0;
    if (d.drag == D_MOVE && d.moved && !d.start.empty()) {
        FormItem* a = f.find(d.start[0].id);
        Rect u = d.start[0].r;
        for (auto& q : d.start) { const float x1 = std::max(u.r(), q.r.r()), y1 = std::max(u.b(), q.r.b()); u.x = std::min(u.x, q.r.x); u.y = std::min(u.y, q.r.y); u.w = x1 - u.x; u.h = y1 - u.y; }
        float dx = mx, dy = my;
        if (a && a->parent) if (FormItem* up = f.find(a->parent)) if (turned(*up)) { float ax = d.px, ay = d.py, bx = g->mx, by = g->my; to_local(*up, ax, ay); to_local(*up, bx, by); dx = bx - ax; dy = by - ay; }
        if (g->mods & 1) { if (fabsf(dx) > fabsf(dy)) dy = 0; else dx = 0; } // Shift: along one axis
        if (a) {
            std::vector<std::array<float, 3>> v, w;
            lines_of(d, f, a->parent, true, v); lines_of(d, f, a->parent, false, w);
            if (d.a.rec != 2) {
                snap_line(d, true, {u.x, u.cx(), u.r()}, v, u.y + dy, u.b() + dy, dx);
                snap_line(d, false, {u.y, u.cy(), u.b()}, w, u.x + dx, u.r() + dx, dy);
            }
            if (g->mods & 1) { if (fabsf(mx) > fabsf(my)) dy = 0; else dx = 0; }
            for (auto& q : d.start) if (FormItem* i = f.find(q.id)) { i->x = roundf(q.r.x + dx); i->y = roundf(q.r.y + dy); }
        }
        if (!animates) d.over = pick(f, 0, g->mx, g->my, &d, true);
        g->cursor = 2;
    }
    if (d.drag == D_SIZE && d.moved) if (FormItem* i = f.find(d.start[0].id)) {
        Rect r = d.start[0].r;
        std::vector<std::array<float, 3>> v, w;
        lines_of(d, f, i->parent, true, v); lines_of(d, f, i->parent, false, w);
        float dx = mx, dy = my;
        const bool askew = turned(*i);
        if (askew) { float ax = d.px, ay = d.py, bx = g->mx, by = g->my; to_local(*i, ax, ay); to_local(*i, bx, by); dx = roundf(bx - ax); dy = roundf(by - ay); }
        else {
        if (d.edges & (ANCHOR_LEFT | ANCHOR_RIGHT)) snap_line(d, true, {d.edges & ANCHOR_LEFT ? r.x : r.r()}, v, r.y, r.b(), dx);
        if (d.edges & (ANCHOR_TOP | ANCHOR_BOTTOM)) snap_line(d, false, {d.edges & ANCHOR_TOP ? r.y : r.b()}, w, r.x, r.r(), dy);
        }
        if (animates) { i->x = r.x; i->y = r.y; i->w = r.w; if (i->h > 0) i->h = r.h; }
        if (d.edges & ANCHOR_LEFT) { dx = std::min(dx, r.w - 16); i->x = roundf(r.x + dx); i->w = roundf(r.r()) - i->x; }
        if (d.edges & ANCHOR_RIGHT) i->w = std::max(16.f, roundf(r.w + dx));
        if (d.edges & ANCHOR_TOP) { dy = std::min(dy, r.h - 16); i->y = roundf(r.y + dy); i->h = roundf(r.b()) - i->y; }
        if (d.edges & ANCHOR_BOTTOM) i->h = std::max(16.f, roundf(r.h + dy));
        if (askew) { // the other side stays where it is seen
            const float vx = r.cx() - (i->x + i->w * .5f), vy = r.cy() - (i->y + (d.edges & (ANCHOR_TOP | ANCHOR_BOTTOM) ? i->h : r.h) * .5f), a = i->turned.angle * PI / 180, sx = vx * i->turned.sx, sy = vy * i->turned.sy;
            i->x += roundf(vx - (sx * cosf(a) - sy * sinf(a))); i->y += roundf(vy - (sx * sinf(a) + sy * cosf(a)));
        }
    }
    if (d.drag == D_TURN && d.moved) if (FormItem* i = f.find(d.start[0].id)) {
        const float a = atan2f(g->my - i->shown.cy(), g->mx - i->shown.cx());
        float by = (a - d.turnFrom) * 180 / PI;
        while (by > 180) by -= 360;
        while (by < -180) by += 360;
        d.turnBy += by; d.turnFrom = a;
        float v = roundf(d.turnWas + d.turnBy);
        const float near_ = roundf(v / 45) * 45;
        if (g->mods & 1) v = roundf(v / 15) * 15; else if (fabsf(v - near_) < 3 && !(g->mods & 4)) v = near_;
        if (keyed) set_key(d, f, *i, A_TURN, v); else i->look.turn = v > 180 ? fmodf(v + 180, 360) - 180 : v < -180 ? fmodf(v - 180, 360) + 180 : v;
        g->cursor = 2;
    }
    if (keyed && d.moved && (d.drag == D_MOVE || d.drag == D_SIZE)) drag_to_keys(d, f, base);
    if (d.drag == D_FORM) { const Rect r = d.start[0].r; const float q = d.snap && !(g->mods & 4) ? 8.f : 1.f; f.w = clampf(roundf((r.w + mx) / q) * q, 80, 10000); f.h = clampf(roundf((r.h + my) / q) * q, 60, 10000); }
    if (d.drag && !g->down[0]) {
        if (d.drag == D_MOVE && d.moved && !animates) drop(d, f, ox, oy);
        if (d.a.rec == 2) { record_end(d, f); d.a.playing = d.a.once = true; }
        if (d.drag == D_BOX && d.moved) {
            const Rect b{std::min(d.px, g->mx), std::min(d.py, g->my), fabsf(mx), fabsf(my)};
            for (auto& i : f.items) { const Rect c = intersect(b, i.shown); if (!i.parent && i.shown.w > 0 && c.w > 0 && c.h > 0 && !picked(d, i.id)) d.sel.push_back(i.id); }
        }
        d.drag = D_NONE;
    }
    if (edges || d.drag == D_SIZE) { const int e = edges ? edges : d.edges; const bool x = e & (ANCHOR_LEFT | ANCHOR_RIGHT), y = e & (ANCHOR_TOP | ANCHOR_BOTTOM); g->cursor = x && y ? 5 : x ? 3 : 4; }
    else if (overGrip || d.drag == D_FORM) g->cursor = 5;
    else if (h.hover && !under) g->cursor = 0;

    // a control from the toolbox
    const bool here = d.tool >= 0 && d.toolOut && view.has(g->mx, g->my);
    if (here) {
        const ToolLook k = tool_look(d.tool);
        const Rect r{g->mx - k.w * .5f, g->my - 14, k.w, std::max(k.h, 28.f)};
        d.over = pick(f, 0, g->mx, g->my, nullptr, true);
        rect(r, 8, fade(ac, .18f)); border(r, 8, 1.5f * s, ac);
        text_center(r, fsz(), 1, T(MG_COL_TEXT), k.title.c_str());
    }
    if (d.tool >= 0 && !g->down[0]) {
        if (here) add_at(d, f, d.tool, ox, oy, false);
        else if (!d.toolOut) add_at(d, f, d.tool, ox, oy, true);
        d.tool = -1; d.toolOut = false;
        lead = nullptr;
    }

    if (FormItem* b = f.find(d.over)) border(b->shown, M(MG_METRIC_CARD_RADIUS), 2 * s, fade(T(MG_COL_SUCCESS), .9f));
    if (!d.drag && !inked && h.hover && under && f.find(under) && !picked(d, under)) around(*f.find(under), 0, 4, 1 * s, fade(ac, .6f));
    if (animates) path_draw(d, f, s);
    for (int k : d.sel) if (FormItem* i = f.find(k)) if (i->shown.w > 0) {
        around(*i, 1 * s, 4, 1.5f * s, k == d.sel.back() ? ac : fade(ac, .6f));
    }
    for (int k : d.sel) if (FormItem* i = f.find(k)) if (i->locked && i->shown.w > 0) { circle(i->shown.r(), i->shown.y, 9 * s, ac); icon("lock", i->shown.r(), i->shown.y, 11 * s, T(MG_COL_ON_ACCENT)); }
    others(f, ox, oy, s);
    d.me.pointer = h.hover && view.has(g->mx, g->my); d.me.x = g->mx - ox; d.me.y = g->my - oy;
    if (inked) lead = nullptr;
    if (d.sel.size() == 1) lead = lead ? f.find(d.sel[0]) : nullptr; // the list may have moved
    if (lead && d.sel.size() == 1 && lead->shown.w > 0) {
        const Rect tg = turn_grip(*lead, s);
        { float x = lead->shown.cx(), y = lead->shown.y; to_world(*lead, x, y); line(x, y, tg.cx(), tg.cy(), 1.2f * s, ac); circle(tg.cx(), tg.cy(), (turns || d.drag == D_TURN ? 7.f : 5.5f) * s, ac); icon("refresh", tg.cx(), tg.cy(), 8 * s, T(MG_COL_ON_ACCENT)); if (turns) g->cursor = 2; }
        for (int e : HANDLES) if (usable(*lead, e)) { const Rect q = grip_of(*lead, e, 4 * s); circle(q.cx(), q.cy(), 4.5f * s, ac); circle(q.cx(), q.cy(), 3 * s, {1, 1, 1, 1}); }
        if (d.drag == D_SIZE || ((d.drag == D_MOVE || d.drag == D_TURN) && d.moved)) {
            const std::string t = d.drag == D_TURN ? form_num(roundf(lead->turned.angle)) + "\xC2\xB0" : d.drag == D_SIZE ? form_num(lead->w) + " x " + form_num(std::max(lead->h, lead->shown.h)) : form_num(lead->x) + ", " + form_num(lead->y);
            const float fs = 12 * s, w = text_w(t.c_str(), nullptr, fs, 1) + 14 * s;
            const Rect q{lead->shown.cx() - w * .5f, lead->shown.b() + 10 * s, w, 20 * s};
            rect(q, 6 * s, ac); text_center(q, fs, 1, T(MG_COL_ON_ACCENT), t.c_str());
        }
    }
    if (d.drag == D_MOVE || d.drag == D_SIZE) for (auto& q : d.guides) {
        FormItem *i = f.find(d.start.empty() ? 0 : d.start[0].id), *b = i ? f.find(i->parent) : nullptr;
        const float x = b ? b->inner.x : ox, y = b ? b->inner.y : oy;
        const Col c = T(MG_COL_DANGER);
        if (q.vertical) line(x + q.at, y + q.a - 6 * s, x + q.at, y + q.b + 6 * s, 1.2f * s, c); else line(x + q.a - 6 * s, y + q.at, x + q.b + 6 * s, y + q.at, 1.2f * s, c);
    }
    if (d.drag == D_BOX && d.moved) { const Rect b{std::min(d.px, g->mx), std::min(d.py, g->my), fabsf(mx), fabsf(my)}; rect(b, 2, fade(ac, .12f)); border(b, 2, 1 * s, ac); }
    for (int k = 0; k < 3; k++) line(grip.x + (3 + 3.f * k) * s, win.b() - 2 * s, win.r() - 2 * s, grip.y + (3 + 3.f * k) * s, 1.2f * s, overGrip || d.drag == D_FORM ? ac : fade(T(MG_COL_TEXT_DIM), .6f));
    mg_canvas_end();
    lay_pop();
    if (d.drag) g->animating = true;
}

void keys(Designer& d, Form& f) {
    if (typing() || !g->popups.empty() || d.drag) return;
    const int C = 2;
    if (take_key(261) || take_key(259)) remove_selected(d, f);
    if (take_key('A', C)) { d.sel.clear(); for (auto& i : f.items) if (!i.parent) d.sel.push_back(i.id); }
    if (take_key('C', C) && !d.sel.empty()) clipboard_set(copy_text(d, f));
    if (take_key('X', C) && !d.sel.empty()) { clipboard_set(copy_text(d, f)); remove_selected(d, f); }
    if (take_key('V', C)) paste(d, f, clipboard_get());
    if (take_key('D', C)) paste(d, f, copy_text(d, f));
    if (take_key('G', C)) wrap_in_card(d, f);
    if (take_key('G', C | 1)) unwrap(d, f);
    if (take_key('L', C)) lock(d, f);
    if (take_key('P', 0) && d.mode == 0) d.pen = d.pen ? 0 : 1;
    if (d.pen && take_key(256)) d.pen = 0;
    if (take_key(256) && !d.sel.empty()) { FormItem* i = f.find(d.sel.back()); const int up = i ? i->parent : 0; d.sel.clear(); if (up) d.sel.push_back(up); }
    const int arrows[4] = {262, 263, 264, 265}; const float ax[4] = {1, -1, 0, 0}, ay[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; k++) for (int m : {0, 1, 2}) if (!d.sel.empty()) while (take_key(arrows[k], m)) for (int id : outermost(d, f)) if (FormItem* i = f.find(id)) {
        if (i->locked) continue;
        if (m == 2) { i->w = std::max(16.f, i->w + ax[k]); if (FORM_KINDS[i->kind].tall) i->h = std::max(16.f, i->h + ay[k]); } // Ctrl: the size
        else { i->x += ax[k] * (m ? 8 : 1); i->y += ay[k] * (m ? 8 : 1); }
    }
}

// ---- panels around it -------------------------------------------------------------------------------------

void toolbox(Designer& d, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_panel_begin("Controls##toolbox", "grid", area.h);
    mg_search("find", d.find, sizeof d.find, "Find");
    const auto own = own_elements();
    auto lower = [](std::string t) { for (char& c : t) c = (char)tolower((u8)c); return t; };
    std::string gone;
    bool head = false;
    for (int k = 0; k < (int)own.size(); k++) {
        const std::string& n = own[(size_t)k].name;
        if (lower(n).find(lower(d.find)) == n.npos) continue;
        if (!head) { head = true; Rect r = alloc(0, 20); text(r.x + 2, r.cy() + 2, fsz() - 1.5f, 1, T(MG_COL_TEXT_FAINT), "Yours"); top().y -= 4; }
        const Rect r = alloc(0, 30), x{r.r() - 26, r.y + 3, 24, 24};
        top().y -= top().gap - 2;
        const u64 id = hash(hash_id("own tool"), n.c_str());
        const Hit h = hit(id, {r.x, r.y, r.w - 28, r.h}, false), del = hit(hash(id, "remove"), x, false);
        const float v = anim(id, 0, h.hover || h.held || del.hover ? 1.f : 0.f, 24);
        rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .07f * v));
        icon("bookmark", r.x + 16, r.cy(), 15, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v));
        text_fit(r.x + 34, r.cy(), r.w - 62, fsz(), 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .4f + .6f * v), n.c_str());
        if (v > .3f) { icon("trash", x.cx(), x.cy(), 13, fade(T(del.hover ? MG_COL_DANGER : MG_COL_TEXT_DIM), v)); set_last(hash(id, "remove"), x, del.hover); mg_tooltip("Remove it from this list. Forms that use it stay as they are"); }
        if (del.click) gone = n;
        else if ((h.held || h.click) && g->pressed[0]) { d.tool = TOOL_OWN + k; d.toolOut = false; d.toolX = g->mx0; d.toolY = g->my0; }
    }
    if (!gone.empty()) { own_element_drop(gone); d.tool = -1; }
    const char* group = "";
    for (int k = 0; k < F_KIND_COUNT; k++) {
        const FormKindInfo& i = FORM_KINDS[k];
        std::string a = i.title, b = d.find;
        for (char& c : a) c = (char)tolower((u8)c);
        for (char& c : b) c = (char)tolower((u8)c);
        if (a.find(b) == a.npos) continue;
        if (strcmp(group, i.group)) { group = i.group; Rect r = alloc(0, 20); text(r.x + 2, r.cy() + 2, fsz() - 1.5f, 1, T(MG_COL_TEXT_FAINT), group); top().y -= 4; }
        const Rect r = alloc(0, 30);
        top().y -= top().gap - 2;
        const u64 id = hash(hash_id("tool"), i.id);
        const Hit h = hit(id, r, false);
        const float v = anim(id, 0, h.hover || h.held ? 1.f : 0.f, 24);
        rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .07f * v));
        icon(i.icon, r.x + 16, r.cy(), 15, mix(T(MG_COL_TEXT_DIM), T(MG_COL_ACCENT2), v));
        text_fit(r.x + 34, r.cy(), r.w - 38, fsz(), 0, mix(T(MG_COL_TEXT_DIM), T(MG_COL_TEXT), .4f + .6f * v), i.title);
        if ((h.held || h.click) && g->pressed[0]) { d.tool = k; d.toolOut = false; d.toolX = g->mx0; d.toolY = g->my0; }
    }
    if (d.tool >= 0 && fabsf(g->mx0 - d.toolX) + fabsf(g->my0 - d.toolY) > 6) d.toolOut = true;
    mg_panel_end();
    lay_pop();
}

bool edit_text(const char* label, std::string& s, const char* hint) {
    std::vector<char> b(s.size() + 1024);
    memcpy(b.data(), s.c_str(), s.size() + 1);
    if (!mg_input_text(label, b.data(), (int)b.size(), hint, 0)) return false;
    s = b.data();
    return true;
}
bool edit_area_of(const char* label, std::string& s, float height) {
    mg_text_muted(label);
    top().y -= 5;
    std::vector<char> b(s.size() + 4096);
    memcpy(b.data(), s.c_str(), s.size() + 1);
    if (!mg_text_area(label, b.data(), (int)b.size(), height, 0)) return false;
    s = b.data();
    return true;
}
void pair(const char* a, float* x, const char* b, float* y, float lo, float hi, const char* fmt = "%.0f", float step = 1) {
    const Rect r = alloc(0, 32);
    const float half = (r.w - 10) * .5f, name = std::max(16.f, std::max(text_w(a, nullptr, fsz(), 0), text_w(b, nullptr, fsz(), 0)) + 6);
    for (int k = 0; k < 2; k++) {
        const float at = r.x + (half + 10) * (float)k;
        text(at, r.cy(), fsz(), 0, T(MG_COL_TEXT_DIM), k ? b : a);
        lay_push(Flow::V, {at + name, r.y, half - name, r.h}, 0);
        mg_number((std::string("##") + (k ? b : a)).c_str(), k ? y : x, step, lo, hi, fmt);
        lay_pop();
    }
}
void anchors(FormItem& i) { // which sides of the surroundings it stays with
    const Rect o = alloc(0, 84);
    text_fit(o.x, o.y + 14, o.w - 130, fsz(), 0, T(MG_COL_TEXT), "Sticks to");
    for (int k = 0; k < 2; k++) text_fit(o.x, o.y + 34 + 15.f * k, o.w - 130, fsz() - 2, 0, T(MG_COL_TEXT_DIM), k ? "size changes" : "When the window");
    const Rect r{o.r() - 116, o.y + 2, 116, 80}, in{r.cx() - 24, r.cy() - 13, 48, 26};
    panel(r, 8, fade(T(MG_COL_FIELD), .6f), T(MG_COL_BORDER));
    rect(in, 5, fade(T(MG_COL_ACCENT), .3f)); border(in, 5, 1, fade(T(MG_COL_ACCENT), .7f));
    const struct { int side; Rect hot; float x1, y1, x2, y2; } bars[] = {
        {ANCHOR_LEFT, {r.x, in.y - 4, in.x - r.x, in.h + 8}, r.x + 5, r.cy(), in.x - 5, r.cy()}, {ANCHOR_RIGHT, {in.r(), in.y - 4, r.r() - in.r(), in.h + 8}, in.r() + 5, r.cy(), r.r() - 5, r.cy()},
        {ANCHOR_TOP, {in.x, r.y, in.w, in.y - r.y}, r.cx(), r.y + 5, r.cx(), in.y - 5}, {ANCHOR_BOTTOM, {in.x, in.b(), in.w, r.b() - in.b()}, r.cx(), in.b() + 5, r.cx(), r.b() - 5}};
    for (auto& b : bars) {
        const Hit h = hit(hash(hash_id("anchor"), std::to_string(b.side).c_str()), b.hot, false);
        if (h.click) i.anchor ^= b.side;
        line(b.x1, b.y1, b.x2, b.y2, i.anchor & b.side ? 4.f : 2.f, i.anchor & b.side ? T(MG_COL_ACCENT) : fade(T(MG_COL_TEXT), h.hover ? .5f : .2f));
    }
}
void value_editor(FormItem& i) {
    std::vector<std::string> l = form_lines(i.items);
    if (i.kind == F_TABLE && !l.empty()) l.erase(l.begin());
    std::vector<const char*> it;
    for (auto& s : l) it.push_back(s.c_str());
    int v = (int)i.num[0];
    switch (FORM_KINDS[i.kind].value) {
    case 'b': mg_toggle("On at the start", &v); i.num[0] = (float)v; break;
    case 'n':
        if (i.kind == F_VOICE) { int own = i.num[0] < 0; if (mg_toggle("The microphone of this computer", &own)) i.num[0] = own ? -1.f : 0.f; if (!own) mg_slider_float("Loudness", &i.num[0], 0, 1, "%.2f"); break; }
        if (i.kind == F_MODEL || i.kind == F_COMPASS) { mg_slider_float("Degrees", &i.num[0], 0, 360, "%.0f"); break; }
        mg_number("Value", &i.num[0], i.kind == F_RATING ? 1 : i.step > 0 ? i.step : 1, i.kind == F_RATING ? 0 : i.lo, std::max(i.lo, i.hi), i.hi - i.lo <= 2 ? "%.2f" : "%.0f"); break;
    case 'r': pair("From", &i.num[0], "To", &i.num[1], i.lo, std::max(i.lo, i.hi)); break;
    case 'i': if (!it.empty()) { it.insert(it.begin(), "Nothing"); v = std::max(0, std::min((int)it.size() - 1, v + 1)); if (mg_combo("Chosen", &v, it.data(), (int)it.size())) i.num[0] = (float)v - 1; } break;
    case 'm': if (!it.empty()) { unsigned m = (unsigned)v; if (mg_multi_combo("Chosen", &m, it.data(), std::min(24, (int)it.size()))) i.num[0] = (float)m; } break;
    case 's':
        if (i.kind == F_ICONPICKER) { char b[64]; snprintf(b, sizeof b, "%s", i.str.c_str()); if (mg_icon_picker("Value", b, sizeof b)) i.str = b; }
        else if (i.kind == F_TEXTAREA) edit_area_of("Value", i.str, 76);
        else edit_text(i.kind == F_PRICE ? "Its button" : i.kind == F_QR ? "Text or address" : "Value", i.str);
        break;
    case 'c': mg_color("Value", i.num); break;
    case 'd': { int m = (int)i.num[1], q = (int)i.num[2]; if (mg_date("Value", &v, &m, &q)) { i.num[0] = (float)v; i.num[1] = (float)m; i.num[2] = (float)q; } break; }
    case 'k': if (mg_keybind("Value", &v)) i.num[0] = (float)v; break;
    default: break;
    }
}
// A color, corners or a size that is the one of the theme until somebody chooses another one.
bool reset_button(const Rect& o, const char* key) {
    const u64 id = hash(hash_id("reset"), key);
    const Rect r{o.r() - 24, o.cy() - 12, 24, 24};
    const Hit h = hit(id, r, false);
    if (h.hover) rect(r, 6, fade(T(MG_COL_TEXT), .1f));
    icon("rotate-left", r.cx(), r.cy(), 13, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM));
    set_last(id, r, h.hover);
    mg_tooltip("Back to the theme");
    return h.click;
}
bool as_theme(const Rect& o, const char* label, const char* now, const Col* c) { // clicked: wants an own one
    const u64 id = hash(hash_id("own"), label);
    const Hit h = hit(id, o, false);
    if (h.hover) rect(o, 6, fade(T(MG_COL_TEXT), .05f));
    text_fit(o.x, o.cy(), o.w - 110, fsz(), 0, T(MG_COL_TEXT), label);
    const float x = c ? o.r() - 30 : o.r() - 4, w = text_w(now, nullptr, fsz() - 1, 0);
    text(x - w, o.cy(), fsz() - 1, 0, h.hover ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM), now);
    if (c) { rect({o.r() - 21, o.cy() - 10.5f, 21, 21}, 6, *c); border({o.r() - 21, o.cy() - 10.5f, 21, 21}, 6, 1, fade(T(MG_COL_TEXT), .2f)); }
    set_last(id, o, h.hover);
    mg_tooltip("As in the theme. Click to choose another one");
    return h.click;
}
void own_color(const char* label, unsigned& v, const Col& usual) {
    const Rect o = alloc(0, 30);
    if (!v) { if (as_theme(o, label, "Theme", &usual)) v = std::max(1u, (unsigned)unhex(usual)); return; }
    if (reset_button(o, label)) { v = 0; return; }
    const Col c = hex(v);
    float k[4] = {c.r, c.g, c.b, c.a};
    lay_push(Flow::V, {o.x, o.y, o.w - 32, o.h}, 0);
    if (mg_color(label, k)) v = std::max(1u, (unsigned)unhex({k[0], k[1], k[2], k[3]})); // 0 would be the theme again
    lay_pop();
}
void own_size(const char* label, float& v, float none, float usual, float lo, float hi, const char* fmt) {
    const bool own = none < 0 ? v >= 0 : v > 0;
    const Rect o = alloc(0, own ? 40.f : 30.f);
    if (!own) { char b[32]; snprintf(b, sizeof b, fmt, usual); if (as_theme(o, label, (std::string("Theme, ") + b).c_str(), nullptr)) v = clampf(usual, lo, hi); return; }
    if (reset_button(o, label)) { v = none; return; }
    lay_push(Flow::V, {o.x, o.y, o.w - 32, o.h}, 0);
    mg_slider_float(label, &v, lo, hi, fmt);
    v = roundf(v);
    lay_pop();
}
void choice(const char* label, int& v, const char* words) {
    std::vector<std::string> s(1);
    for (const char* q = words; *q; q++) if (*q == '|') s.emplace_back(); else s.back() += s.back().empty() ? (char)toupper((u8)*q) : *q;
    std::vector<const char*> it;
    for (auto& q : s) it.push_back(q.c_str());
    mg_combo(label, &v, it.data(), (int)it.size());
}
void opacity_row(FormStyle& s, bool form) {
    float a = clampf(s.opacity, 0, 100) / 100;
    if (mg_opacity("Opacity", &a)) s.opacity = roundf(std::max(form ? .1f : 0.f, a) * 100); // a form nobody can see could not be closed
}
void look_editor(Designer& d, FormStyle& s, int kind, const Theme& usual) { // kind -1 = the form itself
    const bool form = kind < 0;
    static FormStyle kept; static bool has = false;
    if (kind != F_SHAPE && mg_fold_begin("Colors", "palette", &d.openColors)) {
        own_color("Text", s.color, usual.c[MG_COL_TEXT]);
        own_color("Accent", s.accent, usual.c[MG_COL_ACCENT]);
        own_color(form ? "Window" : "Surface", s.fill, usual.c[form ? MG_COL_WINDOW : MG_COL_CARD]);
        own_color("Border", s.edge, usual.c[MG_COL_BORDER]);
        mg_fold_end();
    }
    if (mg_fold_begin("Shape and text", "square", &d.openShape)) {
        if (kind == F_LABEL) choice("Text goes", s.align, FORM_ALIGNS);
        if (!form) { mg_slider_float("Turned", &s.turn, -180, 180, "%.0f\xC2\xB0"); s.turn = roundf(s.turn); }
        if (kind != F_SHAPE) {
        own_size("Corners", s.radius, -1, usual.m[form ? MG_METRIC_WINDOW_RADIUS : kind == F_CARD ? MG_METRIC_CARD_RADIUS : MG_METRIC_FIELD_RADIUS], 0, 40, "%.0f px");
        own_size("Border width", s.line, -1, usual.m[MG_METRIC_BORDER_WIDTH], 0, 8, "%.0f px");
        own_size("Text size", s.font, 0, usual.m[MG_METRIC_FONT_SIZE], 8, 40, "%.0f px");
        }
        mg_slider_float("Shadow", &s.shadow, 0, 100, "%.0f%%");
        if (!form) mg_slider_float("Glow", &s.glow, 0, 100, "%.0f%%");
        s.shadow = roundf(s.shadow); s.glow = roundf(s.glow);
        mg_fold_end();
    }
    if (!form && mg_fold_begin("Effect and entrance", "sparkles", &d.openMotion)) {
        choice("Effect", s.effect, FORM_EFFECTS);
        choice("Enters", s.motion, FORM_MOTIONS);
        if (s.motion) mg_slider_float("After", &s.delay, 0, 3, "%.2f s");
        mg_fold_end();
    }
    if (!form && mg_fold_begin("Mask and fade", "crop", &d.openMask)) {
        choice("Cut to", s.mask, FORM_MASKS);
        if (s.mask == MG_MASK_ROUND || s.mask == MG_MASK_ELLIPSE || s.mask == MG_MASK_STAR || s.mask == MG_MASK_SLANT || s.mask == MG_MASK_TICKET) { mg_slider_float("How much", &s.cut, 0, 100, "%.0f%%"); s.cut = roundf(s.cut); }
        choice("Fades at", s.fade, FORM_FADES);
        if (s.fade) { mg_slider_float("How far", &s.fading, 1, 100, "%.0f%%"); s.fading = roundf(s.fading); }
        mg_fold_end();
    }
    mg_row_begin(3);
    if (mg_button_ex("Copy##look", "", 0)) { kept = s; has = true; mg_notify(MG_SUCCESS, "Look copied", "Paste it on other controls.", 2); }
    mg_tooltip("Copies opacity, colors, shape and effect");
    mg_disabled_begin(!has);
    if (mg_button_ex("Paste##look", "", 0) && has) s = kept;
    mg_disabled_end();
    if (mg_button_ex("Reset##look", "", 0)) s = FormStyle();
    mg_row_end();
}
Theme theme_of(const Form& f, bool own) { Form q; q.theme = f.theme; if (own) q.look = f.look; Themed use(q); return g->th; }

void align_buttons(Designer& d, Form& f) {
    const char* const TIPS[] = {"Left edges", "Centers, side by side", "Right edges", "Top edges", "Centers, one above the other", "Bottom edges", "Same width", "Same height", "Same space across", "Same space down"};
    const Rect r = alloc(0, 62);
    const float c = r.w / 5;
    for (int k = 0; k < 10; k++) {
        const Rect b{r.x + c * (float)(k % 5) + 2, r.y + 31.f * (float)(k / 5) + 1, c - 4, 29};
        const u64 id = hash(hash_id("align"), std::to_string(k).c_str());
        const bool off = (k >= 6 && d.sel.size() < 2) || (k >= 8 && d.sel.size() < 3);
        Hit h;
        if (!off) h = hit(id, b, false);
        rect(b, 6, fade(T(MG_COL_TEXT), h.held ? .16f : h.hover ? .1f : .045f));
        const Col q = fade(h.hover ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT), off ? .25f : .85f);
        const float x = b.cx(), y = b.cy();
        if (k < 3) { const float e = x + (float)(k - 1) * 9; rect({e - .75f, y - 9, 1.5f, 18}, 0, q); const float w1 = 14, w2 = 8; for (int j = 0; j < 2; j++) { const float w = j ? w2 : w1; rect({k == 0 ? e + 2 : k == 1 ? e - w * .5f : e - 2 - w, y - 6 + 7.f * (float)j, w, 5}, 1.5f, q); } }
        else if (k < 6) { const float e = y + (float)(k - 4) * 9; rect({x - 9, e - .75f, 18, 1.5f}, 0, q); for (int j = 0; j < 2; j++) { const float w = j ? 8.f : 14.f; rect({x - 6 + 7.f * (float)j, k == 3 ? e + 2 : k == 4 ? e - w * .5f : e - 2 - w, 5, w}, 1.5f, q); } }
        else if (k == 6 || k == 7) { const Rect a = k == 6 ? Rect{x - 8, y - 6, 16, 5} : Rect{x - 6, y - 8, 5, 16}, z = k == 6 ? Rect{x - 8, y + 1, 16, 5} : Rect{x + 1, y - 8, 5, 16}; rect(a, 1.5f, q); rect(z, 1.5f, q); }
        else for (int j = -1; j < 2; j++) rect(k == 8 ? Rect{x - 2 + 7.f * (float)j, y - 7, 4, 14} : Rect{x - 7, y - 2 + 7.f * (float)j, 14, 4}, 1.2f, q);
        if (h.click) align(d, f, k);
        set_last(id, b, h.hover);
        mg_tooltip(TIPS[k]);
    }
}
void sound_editor(const char* label, std::string& s) {
    std::vector<const char*> it{"None"};
    int at = 0;
    for (int k = 0; k < mg_sound_preset_count(); k++) { it.push_back(mg_sound_preset(k)); if (s == it.back()) at = k + 1; }
    if (!s.empty() && !at) { it.push_back(s.c_str()); at = (int)it.size() - 1; } // one of the program itself
    if (mg_combo(label, &at, it.data(), (int)it.size())) { const std::string now = at ? it[(size_t)at] : ""; s = now; if (at) mg_sound_play(now.c_str(), .7f, 1, 0); }
}
void music_editor(Form& f) {
    std::vector<const char*> it{"As before"};
    int at = 0;
    for (int k = 0; *mg_ui_sound_pack_name(k); k++) { it.push_back(mg_ui_sound_pack_name(k)); if (f.sounds == it.back()) at = k + 1; }
    if (mg_combo("Control sounds", &at, it.data(), (int)it.size())) { f.sounds = at ? it[(size_t)at] : ""; if (at) mg_sound_play("tap", .5f, 1, 0); }
    it = {"As before", "none"};
    at = f.music == "none" ? 1 : 0;
    for (int k = 0; k < mg_soundtrack_count(); k++) { it.push_back(mg_soundtrack_name(k)); if (f.music == it.back()) at = k + 2; }
    const bool plays = !f.music.empty() && f.music == mg_soundtrack_now();
    if (mg_combo("Soundtrack", &at, it.data(), (int)it.size())) { f.music = at ? it[(size_t)at] : ""; if (*mg_soundtrack_now()) mg_soundtrack(at > 1 ? it[(size_t)at] : "", .6f); }
    if (at > 1) {
        mg_text_muted(mg_soundtrack_about(at - 2));
        if (mg_button_ex(plays ? "Stop##soundtrack" : "Listen##soundtrack", plays ? "square" : "play", 0)) mg_soundtrack(plays ? "" : f.music.c_str(), .6f);
    }
}
void page_strip(Designer& d, Form& f, const Rect& area) { // the pages of a project
    clip_push(area);
    float wide = 0;
    std::vector<float> w;
    for (auto& q : d.p.pages) { w.push_back(std::min(200.f, text_w(q.name.c_str(), nullptr, fsz(), 1)) + 44); wide += w.back() + 6; }
    const float room = area.w - 40, by = wide > room ? room / wide : 1; // narrower, so all of them stay in sight
    float x = area.x;
    int go = -1;
    for (int k = 0; k < (int)d.p.pages.size(); k++) {
        const Rect r{x, area.y, std::max(20.f, w[(size_t)k] * by), area.h};
        const u64 id = hash(hash_id("page"), std::to_string(k).c_str());
        const Hit h = hit(id, r);
        const bool on = k == d.page;
        panel(r, M(MG_METRIC_FIELD_RADIUS), on ? mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .3f), 1) : fade(T(MG_COL_FIELD), h.hover ? .9f : .45f), on ? T(MG_COL_ACCENT) : T(MG_COL_BORDER));
        icon(k == d.p.start ? "home" : "file", r.x + 16, r.cy(), 14, on ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
        text_fit(r.x + 29, r.cy(), r.w - 34, fsz(), on ? 1 : 0, on ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM), d.p.pages[(size_t)k].name.c_str());
        focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
        set_last(id, r, h.hover);
        mg_tooltip(k == d.p.start ? "The program starts here. Right click for more" : "Right click for more");
        if (h.click) go = k;
        if (h.hover && g->pressed[1]) { go = k; d.pageOf = k; d.pageFresh = true; mg_popup_open("designer page menu"); }
        x += r.w + 6 * by;
    }
    const Rect r{x, area.y, 32, area.h};
    const u64 id = hash_id("page add");
    const Hit h = hit(id, r);
    if (h.hover) rect(r, M(MG_METRIC_FIELD_RADIUS), fade(T(MG_COL_TEXT), .08f));
    icon("plus", r.cx(), r.cy(), 16, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM));
    focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
    set_last(id, r, h.hover);
    mg_tooltip("Add a page");
    if (h.click) mg_modal_open("designer page");
    clip_pop();
    if (go >= 0) { d.trail.clear(); open_page(d, f, go); }
}
void properties(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    const bool one = d.sel.size() == 1;
    FormItem* i = one ? f.find(d.sel[0]) : nullptr;
    const std::string title = i ? FORM_KINDS[i->kind].title : d.sel.empty() ? "Form" : std::to_string(d.sel.size()) + " controls";
    mg_panel_begin((title + "##properties").c_str(), i ? FORM_KINDS[i->kind].icon : "sliders", area.h);
    id_push(i ? std::to_string(i->id).c_str() : d.sel.empty() ? "form" : "many");
    if (i) {
        for (auto& m : collab_members(f.name)) if (m.id != collab_me(f.name) && std::find(m.at.picked.begin(), m.at.picked.end(), i->name) != m.at.picked.end()) { // two at the same control
            const Rect r = alloc(0, 28);
            const Col c = member_color(m.id);
            rect(r, 6, fade(c, .16f)); face(m.name, r.x + 15, r.cy(), 19, 0, &c);
            text_fit(r.x + 30, r.cy(), r.w - 36, fsz() - 1, 0, T(MG_COL_TEXT), (m.name + " is here too").c_str());
        }
        const char* p = FORM_KINDS[i->kind].props;
        auto has = [&](const char* w) { std::string s = std::string(" ") + p + " "; return s.find(std::string(" ") + w + " ") != s.npos; };
        std::string name = i->name;
        if (edit_text("Name", name) && !name.empty()) form_rename(f, *i, name);
        if (d.scripts && *form_gives(*i)) {
            if (mg_button_ex("Its function", "code", 0)) d.out = "function " + long_name(d, *i);
            mg_tooltip(d.inside ? "Opens the function that runs when somebody uses it (F7). It is in the script of this form" : "Opens the function that runs when somebody uses it (F12)");
        }
        opacity_row(i->look, false);
        if (has("text")) { if (i->kind == F_MARKDOWN || i->kind == F_LABEL) edit_area_of("Text", i->text, 62); else edit_text("Text", i->text); }
        if (has("hint")) edit_text(i->kind == F_STAT ? "Change" : i->kind == F_BADGE ? "Label" : i->kind == F_TILE ? "Second line" : i->kind == F_BUBBLE ? "Name | time" : i->kind == F_PRICE ? "Price | for how long" : "Hint", i->hint);
        if (i->kind == F_PRICE) edit_text("Small sign on top", i->icon);
        else if (has("icon")) { char b[64]; snprintf(b, sizeof b, "%s", i->icon.c_str()); if (mg_icon_picker("Icon", b, sizeof b)) i->icon = b; }
        if (*FORM_KINDS[i->kind].styles) {
            std::vector<std::string> s;
            for (const char* q = FORM_KINDS[i->kind].styles;; q++) { if (s.empty() || *q == '|') { s.emplace_back(); if (*q == '|') continue; } if (!*q) break; s.back() += *q; }
            std::vector<const char*> it;
            for (auto& q : s) it.push_back(q.c_str());
            mg_combo("Style", &i->style, it.data(), (int)it.size());
        }
        if (has("items")) edit_area_of(i->kind == F_TABLE ? "Rows, cells between |, first the header" : i->kind == F_CHART ? "Numbers, one per line" : i->kind == F_DONUT ? "Name = number, one per line" : i->kind == F_TABS ? "Tabs, one per line" : i->kind == F_ACTIVITY ? "Title | detail | time" : i->kind == F_FAQ ? "Question | answer" : i->kind == F_PRICE ? "What is in it. A - in front: it is not" : i->kind == F_SLOTS ? "Icon = how many, an empty line is an empty slot" : i->kind == F_RADAR ? "Name = number, one per line" : i->kind == F_EQUALIZER ? "Names, one per line" : i->kind == F_RINGS ? "Name = number, one per line" : i->kind == F_TREND ? "Numbers, one per line" : i->kind == F_CODEBOX ? "Code" : i->kind == F_SWATCHES ? "Colors, one per line" : i->kind == F_CAROUSEL ? "Icon | title | text" : "Choices, one per line", i->items, 92);
        if (has("min")) pair("Min", &i->lo, "Max", &i->hi, -1e6f, 1e6f, i->hi - i->lo <= 2 ? "%.2f" : "%.0f"); else if (has("max")) mg_number(i->kind == F_SLOTS ? "In a row" : i->kind == F_PIN ? "Digits" : "Most", &i->hi, 1, 1, i->kind == F_HEALTH || i->kind == F_RADAR || i->kind == F_PAGES || i->kind == F_RINGS || i->kind == F_PLAYER ? 1e6f : i->kind == F_SLOTS ? 40.f : i->kind == F_PIN ? 12.f : 10.f, "%.0f");
        if (i->kind == F_TICKER) mg_number("Pixels in a second", &i->step, 5, -500, 500, "%.0f"); else if (i->kind == F_HOLD) mg_number("Seconds", &i->step, .1f, .1f, 60, "%.1f"); else if (i->kind == F_MODEL) { const char* const HOW[] = {"Lines", "Points", "Lines and points", "Thick lines"}; int k = (int)clampf(i->step, 0, 3); if (mg_combo("Drawn as", &k, HOW, 4)) i->step = (float)k; } else if (has("step")) mg_number("Step", &i->step, .1f, 0, 1e6f, "%.2f");
        if (has("format")) {
            const char* const F[] = {"", "%.1f", "%.2f", "%.0f%%", "%.0f px", "%.0f ms"}; const char* const S[] = {"12", "12.3", "12.34", "12%", "12 px", "12 ms"};
            int k = 0;
            for (int q = 0; q < 6; q++) if (i->format == F[q]) k = q;
            if (mg_combo("Shown as", &k, S, 6)) i->format = F[k];
        }
        if (has("value")) value_editor(*i);
        if (i->kind == F_SHAPE) shape_editor(*i);
        if (i->kind == F_DRAW) pen_editor(d);
        if (i->kind == F_PARTICLES) particle_editor(*i);
        mg_separator();
        pair("X", &i->x, "Y", &i->y, -10000, 10000);
        if (FORM_KINDS[i->kind].tall) pair("W", &i->w, "H", &i->h, 8, 10000); else mg_number("Width", &i->w, 1, 8, 10000, "%.0f");
        anchors(*i);
        if (FormItem* b = f.find(i->parent)) if (b->kind == F_TABS) {
            std::vector<std::string> l = form_lines(b->items);
            std::vector<const char*> it;
            for (auto& s : l) it.push_back(s.c_str());
            if (!it.empty() && mg_combo("On tab", &i->page, it.data(), (int)it.size())) b->num[0] = (float)i->page;
        }
        mg_separator();
        int on = i->enabled, seen = i->visible;
        if (mg_toggle("Can be used", &on)) i->enabled = on != 0;
        if (mg_toggle("Visible", &seen)) i->visible = seen != 0;
        int fixed = i->locked;
        if (mg_toggle("Locked in place", &fixed)) i->locked = fixed != 0;
        if (!FORM_KINDS[i->kind].box) edit_text("Tooltip", i->tooltip);
        if (!FORM_KINDS[i->kind].box) {
            const bool link = i->goes.compare(0, 4, "http") == 0;
            std::vector<std::string> to{"Nothing", "Go to the page before", "Close the window", "Open a web address"};
            int at = i->goes.empty() ? 0 : i->goes == "back" ? 1 : i->goes == "close" ? 2 : link ? 3 : -1;
            if (d.many) for (auto& q : d.p.pages) { if (q.name == i->goes && !link) at = (int)to.size(); to.push_back("Go to " + q.name); }
            std::vector<const char*> it;
            for (auto& s : to) it.push_back(s.c_str());
            if (mg_combo("When it is clicked", &at, it.data(), (int)it.size())) i->goes = at == 0 ? "" : at == 1 ? "back" : at == 2 ? "close" : at == 3 ? "https://" : d.p.pages[(size_t)at - 4].name;
            if (link) edit_text("Address", i->goes);
            sound_editor("Sound of a click", i->sound);
            const std::string gives = form_gives(*i);
            if (!gives.empty()) { // the function that the Code tab writes for it
                const size_t cut = i->does.find(' ');
                const std::string id = i->does.substr(0, cut);
                std::string what_on = cut == i->does.npos ? "" : i->does.substr(cut + 1);
                std::vector<const char*> what{"Nothing yet"};
                std::vector<const FormAction*> of{nullptr};
                int now = 0;
                for (auto& a : FORM_ACTIONS) if (!*a.gives || (" " + std::string(a.gives) + " ").find(" " + gives + " ") != std::string::npos) { if (id == a.id) now = (int)what.size(); what.push_back(a.title); of.push_back(&a); }
                if (mg_combo("In your game", &now, what.data(), (int)what.size())) i->does = now ? std::string(of[(size_t)now]->id) + " " : "";
                mg_tooltip("The Code tab writes this function for Unity and Roblox");
                if (now && *of[(size_t)now]->on && edit_text(of[(size_t)now]->on, what_on, of[(size_t)now]->hint)) i->does = std::string(of[(size_t)now]->id) + " " + what_on;
            }
        }
        if (i->kind == F_INPUT) {
            std::vector<const char*> it{"Nothing"};
            std::vector<std::string> to{""};
            int at = 0;
            for (auto& b : f.items) if (b.kind == F_BUTTON) { if (b.name == i->enter) at = (int)it.size(); it.push_back(b.name.c_str()); to.push_back(b.name); }
            if (mg_combo("Enter presses", &at, it.data(), (int)it.size())) i->enter = to[(size_t)at];
        }
        if (d.creator && !f.clips.empty()) { mg_separator(); starts_editor(f, *i); }
        mg_separator();
        look_editor(d, i->look, i->kind, theme_of(f, true));
        mg_separator();
    } else if (d.sel.empty()) {
        edit_text("Title", f.title);
        opacity_row(f.look, true);
        pair("W", &f.w, "H", &f.h, 60, 10000, "%.0f", 8);
        const char* const SIZES[] = {"Own", "Small, 320 x 240", "Medium, 480 x 360", "Large, 800 x 600", "Wide, 960 x 540", "Phone, 360 x 640", "Side panel, 280 x 560"};
        const float WH[][2] = {{0, 0}, {320, 240}, {480, 360}, {800, 600}, {960, 540}, {360, 640}, {280, 560}};
        int fit = 0;
        for (int k = 1; k < 7; k++) if (f.w == WH[k][0] && f.h == WH[k][1]) fit = k;
        if (mg_combo("Size", &fit, SIZES, 7) && fit) { f.w = WH[fit][0]; f.h = WH[fit][1]; d.placed = false; }
        // Hundreds of themes: first what kind, then which one.
        std::vector<std::string> kinds{"All kinds"}, names{"The app's"};
        static int kind = 0;
        for (int k = 0; k < mg_theme_count(); k++) { const std::string q = mg_theme_group(mg_theme_name(k)); if (std::find(kinds.begin(), kinds.end(), q) == kinds.end()) kinds.push_back(q); }
        std::vector<const char*> kp, it;
        for (auto& q : kinds) kp.push_back(q.c_str());
        kind = std::min(kind, (int)kinds.size() - 1);
        mg_combo("Kind of theme", &kind, kp.data(), (int)kp.size());
        for (int k = 0; k < mg_theme_count(); k++) if (!kind || kinds[(size_t)kind] == mg_theme_group(mg_theme_name(k)) || f.theme == mg_theme_name(k)) names.push_back(mg_theme_name(k));
        int at = 0;
        for (size_t k = 0; k < names.size(); k++) { it.push_back(names[k].c_str()); if (names[k] == f.theme) at = (int)k; }
        if (mg_combo("Theme", &at, it.data(), (int)it.size())) { f.theme = at ? names[(size_t)at] : ""; f.palette.clear(); }
        auto preset = [](const char* label, std::string& s, int count, const char* (*name)(int)) {
            std::vector<const char*> q{"The theme's"};
            int now = 0;
            for (int k = 0; k < count; k++) { q.push_back(name(k)); if (s == name(k)) now = k + 1; }
            if (mg_combo(label, &now, q.data(), (int)q.size())) s = now ? name(now - 1) : "";
        };
        preset("Glass", f.glass, mg_glass_preset_count(), mg_glass_preset_name);
        preset("Light", f.bloom, mg_bloom_preset_count(), mg_bloom_preset_name);
        char back[64];
        snprintf(back, sizeof back, "%s", f.background.c_str());
        if (mg_background_picker("Background", back, sizeof back)) { f.background = back; f.shader.clear(); }
        if (!f.background.empty()) { mg_slider_float("Strength", &f.backdrop, 0, 100, "%.0f%%"); f.backdrop = roundf(f.backdrop); }
        mg_row_begin(2);
        if (mg_button_ex("My background", "sparkles", 0)) own_studio_open(0);
        mg_tooltip("Make a background of your own, with sliders or code");
        if (mg_button_ex("My theme", "palette", 0)) own_studio_open(1);
        mg_tooltip("Make a theme of your own, from one color or in detail");
        mg_row_end();
        int bar = f.titlebar, size = f.resize;
        if (mg_toggle("Title bar", &bar)) f.titlebar = bar != 0;
        if (mg_toggle("Can be resized", &size)) f.resize = size != 0;
        music_editor(f);
        mg_separator();
        look_editor(d, f.look, -1, theme_of(f, false));
        mg_text_muted("Drag a control from the left onto the form, or click it. Click a control to change it.");
    } else {
        FormItem* first = f.find(d.sel.back());
        float w = first ? first->w : 0;
        if (first && mg_number("Width", &w, 1, 8, 10000, "%.0f")) for (int id : d.sel) if (FormItem* q = f.find(id)) q->w = w;
        int on = first && first->enabled, seen = first && first->visible;
        if (mg_toggle("Can be used", &on)) for (int id : d.sel) if (FormItem* q = f.find(id)) q->enabled = on != 0;
        if (mg_toggle("Visible", &seen)) for (int id : d.sel) if (FormItem* q = f.find(id)) q->visible = seen != 0;
        int fixed = first && first->locked;
        if (mg_toggle("Locked in place", &fixed)) for (int id : d.sel) if (FormItem* q = f.find(id)) q->locked = fixed != 0;
        mg_separator();
        if (first) { // shows the look of the last one; what changes goes to all of them
            FormStyle s2 = first->look;
            const FormStyle was = s2;
            opacity_row(s2, false);
            look_editor(d, s2, first->kind, theme_of(f, true));
            for (const char* k : FORM_STYLE_KEYS) { const std::string v = style_get(s2, k); if (v != style_get(was, k)) for (int id : d.sel) if (FormItem* q = f.find(id)) style_set(q->look, k, v); }
        }
        mg_separator();
    }
    if (!d.sel.empty()) {
        mg_text_muted(one ? "Line up inside the form" : "Line up with the last one");
        align_buttons(d, f);
        mg_row_begin(2);
        if (mg_button_ex("To the front", "arrow-up", 0)) reorder(d, f, true);
        if (mg_button_ex("To the back", "arrow-down", 0)) reorder(d, f, false);
        if (mg_button_ex("Duplicate", "copy", 0)) paste(d, f, copy_text(d, f));
        if (mg_button_ex("Into a card", "square", 0)) wrap_in_card(d, f);
        if (mg_button_ex("Delete", "trash", MG_BUTTON_DANGER)) remove_selected(d, f);
        mg_row_end();
    }
    id_pop();
    mg_panel_end();
    lay_pop();
}
void outline(Designer& d, Form& f, int parent, int depth) {
    if (depth > 32) return;
    for (size_t k = 0; k < f.items.size(); k++) {
        const FormItem i = f.items[k];
        if (i.parent != parent) continue;
        const Rect o = alloc(0, 26);
        top().y -= top().gap - 1;
        const Rect r = o;
        const u64 id = hash(hash_id("outline"), std::to_string(i.id).c_str());
        const Hit h = hit(id, r, false);
        const bool on = picked(d, i.id);
        rect(r, 6, on ? fade(T(MG_COL_ACCENT), .24f) : fade(T(MG_COL_TEXT), h.hover ? .06f : 0.f));
        const float x = r.x + 8 + 14.f * (float)depth;
        icon(FORM_KINDS[i.kind].icon, x + 6, r.cy(), 13, on ? T(MG_COL_ACCENT2) : T(MG_COL_TEXT_DIM));
        text_fit(x + 20, r.cy(), r.r() - x - 24, fsz() - .5f, 0, i.visible ? T(MG_COL_TEXT) : T(MG_COL_TEXT_FAINT), i.name.c_str());
        float side = r.r() - 12;
        for (auto& m : collab_members(f.name)) if (m.id != collab_me(f.name) && std::find(m.at.picked.begin(), m.at.picked.end(), i.name) != m.at.picked.end()) { circle(side, r.cy(), 5, member_color(m.id)); side -= 14; }
        if (i.locked) icon("lock", side, r.cy(), 12, T(MG_COL_TEXT_DIM));
        if (h.click) {
            if (g->mods & 3) { if (on) d.sel.erase(std::find(d.sel.begin(), d.sel.end(), i.id)); else d.sel.push_back(i.id); } else d.sel = {i.id};
            for (int q = i.id; q;) { FormItem *c = f.find(q), *b = c ? f.find(c->parent) : nullptr; if (b && b->kind == F_TABS) b->num[0] = (float)c->page; q = b ? b->id : 0; } // open the tabs around it
        }
        outline(d, f, i.id, depth + 1);
    }
}

void people(Designer& d, Form& f) { // everybody, and what they do right now
    const int me = collab_me(f.name);
    for (auto& m : collab_members(f.name)) {
        const Rect r = alloc(0, 40);
        top().y -= top().gap - 2;
        const u64 id = hash(hash_id("person"), std::to_string(m.id).c_str());
        const Hit h = m.id == me ? Hit() : hit(id, r, false);
        const bool on = d.follow == m.id;
        const Col c = member_color(m.id);
        rect(r, 7, on ? fade(c, .22f) : fade(T(MG_COL_TEXT), h.hover ? .07f : 0.f));
        face(m.name, r.x + 19, r.cy(), 28, 0, &c);
        text_fit(r.x + 40, r.y + 12, r.w - (on ? 62.f : 44.f), fsz() - .5f, 1, T(MG_COL_TEXT), (m.name + (m.id == me ? " (you)" : m.id == 0 ? " (host)" : "")).c_str());
        text_fit(r.x + 40, r.y + 28, r.w - (on ? 62.f : 44.f), fsz() - 2, 0, T(MG_COL_TEXT_DIM), (m.id == me ? d.me.doing : m.at.doing).c_str());
        if (on) icon("eye", r.r() - 14, r.cy(), 15, c);
        if (h.click) d.follow = on ? -1 : m.id;
        if (m.id != me) { set_last(id, r, h.hover); mg_tooltip(on ? "Stop following" : "Follow: the view goes along with this person"); }
    }
}
void bar(Designer& d, Form& f, const Rect& area) { // below the canvas
    float x = area.x;
    auto button = [&](const char* key, const char* ic, const std::string& t, const char* tip) {
        const float w = t.empty() ? 28.f : text_w(t.c_str(), nullptr, fsz() - 1, 0) + (*ic ? 38.f : 18.f);
        const Rect r{x, area.y, w, area.h};
        const u64 id = hash(hash_id("bar"), key);
        const Hit h = hit(id, r, false);
        const Col c = h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM);
        if (h.hover) rect(r, 6, fade(T(MG_COL_TEXT), .08f));
        if (*ic) icon(ic, r.x + 14, r.cy(), 14, c);
        if (!t.empty()) text(r.x + (*ic ? 28.f : 9.f), r.cy(), fsz() - 1, 0, c, t.c_str());
        set_last(id, r, h.hover);
        mg_tooltip(tip);
        x += w + 2;
        return h.click;
    };
    float to = 0;
    if (button("out", "zoom-out", "", "Smaller")) to = d.zoom / 1.25f;
    if (button("one", "", std::to_string((int)lroundf(d.zoom * 100)) + "%", "Real size")) to = 1;
    if (button("in", "zoom-in", "", "Larger")) to = d.zoom * 1.25f;
    if (to > 0) { to = clampf(to, .25f, 3); d.x += d.view[3] * .5f * (1 / d.zoom - 1 / to); d.y += d.view[4] * .5f * (1 / d.zoom - 1 / to); d.zoom = to; }
    if (d.creator && d.mode == 0 && button("pen", d.pen ? "x" : "pen", d.pen ? "Stop drawing" : "Draw", "Draw with the mouse, right on the form (P)")) d.pen = d.pen ? 0 : 1;
    const auto p = problems(d, f);
    if (button("blocks", "layers", "Blocks", "Parts that are ready to use (Ctrl+B)")) mg_modal_open("designer blocks");
    if (button("market", "store", "Market", "Forms people shared, and a place to share yours")) market_open(false);
    if (button("ai", "robot", "AI", "Let Claude, ChatGPT, Gemini or Copilot work on your forms")) mg_modal_open("designer ai");
    if (button("pro", mg_pro() ? "check-circle" : "gem", "Pro", mg_pro() ? "MeGUI Pro is on" : "What MeGUI Pro has")) mg_modal_open("designer pro");
    if (!d.many && button("pages", "file-plus", "Pages", "Makes a project with several pages")) mg_modal_open("designer page");
    if (button("check", p.empty() ? "check" : "warning", p.empty() ? "No problems" : std::to_string(p.size()) + (p.size() == 1 ? " problem" : " problems"), "What does not fit, overlaps or has no text")) if (!p.empty()) mg_popup_open("designer problems");
    std::string t;
    if (FormItem* i = d.sel.size() == 1 ? f.find(d.sel[0]) : nullptr) t = i->name + "   " + form_num(i->x) + ", " + form_num(i->y) + "   " + form_num(i->w) + " x " + form_num(box_of(*i).h);
    else t = d.sel.empty() ? "Ctrl+K: everything you can do" : std::to_string(d.sel.size()) + " selected";
    const float w = std::min(area.r() - x - 8, text_w(t.c_str(), nullptr, fsz() - 1, 0));
    if (w > 30) text_fit(area.r() - w - 4, area.cy(), w + 2, fsz() - 1, 0, T(MG_COL_TEXT_DIM), t.c_str());
}

void preview(Designer& d, Form& f, const Rect& whole) {
    Rect area = whole;
    if (d.creator && !f.clips.empty()) { // its animations, to start by hand
        area.y += 42; area.h -= 42;
        lay_push(Flow::V, {whole.x, whole.y, whole.w, 34}, 0);
        const size_t n = std::min<size_t>(f.clips.size(), 8);
        mg_row_begin((int)n);
        for (size_t k = 0; k < n; k++) if (mg_button_ex((f.clips[k].name + "##play").c_str(), "play", 0)) mg_form_play(PREVIEW, f.clips[k].name.c_str());
        mg_row_end();
        lay_pop();
    }
    const std::string t = form_text(f);
    Form& v = form_make(PREVIEW);
    if (d.preview != t || d.pw <= 0) { std::string err; form_parse(v, t.c_str(), err); d.preview = t; d.pw = f.w; d.ph = f.h; if (d.event.empty() || !d.many) d.event = "Try it. Drag the corner to see what sticks to which side."; }
    const float p = M(MG_METRIC_PADDING), hh = head_h(v);
    panel(area, M(MG_METRIC_CARD_RADIUS), fade(T(MG_COL_FIELD), .4f), T(MG_COL_BORDER));
    clip_push(area.inset(1));
    const float w = std::min(d.pw + 2 * p, area.w - 24), h = std::min(d.ph + 2 * p + hh, area.h - 60);
    const Rect win{floorf(area.cx() - w * .5f), floorf(area.y + 16), w, h};
    {
        Themed use(v);
        const float solid = g->alpha;
        g->alpha *= clampf(v.look.opacity, 0, 100) / 100;
        frame_of(v, win);
        const Rect in{win.x, win.y + hh, win.w, win.h - hh};
        scroll_begin(hash_id("preview"), in, p, M(MG_METRIC_GAP), false);
        const Rect c{top().x, top().y, in.w - 2 * p, in.h - 2 * p};
        form_draw(v, c, {});
        scroll_end();
        g->alpha = solid;
    }
    if (!v.went.empty()) {
        const std::string to = v.went;
        v.went.clear();
        const int k = to == "back" ? (d.trail.empty() ? -1 : d.trail.back()) : d.many ? d.p.find(to) : -1;
        if (to.compare(0, 4, "http") == 0) open_link(to);
        if (k >= 0 && k < (int)d.p.pages.size() && k != d.page) {
            if (to == "back") d.trail.pop_back(); else d.trail.push_back(d.page);
            open_page(d, f, k);
            d.event = "This is " + d.p.pages[(size_t)k].name + " now.";
            clip_pop();
            return;
        }
    }
    for (auto& i : v.items) if (i.event) d.event = i.name + (form_acts(i.kind) ? " was clicked" : i.kind == F_COUNTDOWN ? " came to its end" : i.kind == F_PASSWORD || i.kind == F_PIN || (i.kind == F_INPUT && i.style == 1) ? " was changed" : " is now " + std::string(FORM_KINDS[i.kind].value == 's' ? "\"" + i.str.substr(0, 60) + "\"" : FORM_KINDS[i.kind].value == 'i' ? "\"" + std::string(mg_form_text(PREVIEW, i.name.c_str())) + "\"" : form_prop(i, "value")));
    const Rect grip{win.r() - 12, win.b() - 12, 18, 18};
    const Hit q = hit(hash_id("preview size"), grip, false);
    if (q.held && g->pressed[0]) { d.grabW = d.pw - 2 * g->mx; d.grabH = d.ph - g->my; }
    if (q.held) { d.pw = clampf(2 * g->mx + d.grabW, 80, area.w - 24 - 2 * p); d.ph = clampf(g->my + d.grabH, 60, area.h - 60 - 2 * p - hh); g->animating = true; } // it stays in the middle, so both sides move
    if (q.hover || q.held) g->cursor = 5;
    for (int k = 0; k < 3; k++) line(win.r() - 11 + 3.f * (float)k, win.b() - 3, win.r() - 3, win.b() - 11 + 3.f * (float)k, 1.2f, q.hover || q.held ? T(MG_COL_ACCENT) : T(MG_COL_TEXT_DIM));
    text_center({area.x, area.b() - 32, area.w, 24}, fsz(), 0, T(MG_COL_TEXT_DIM), d.event.c_str());
    clip_pop();
}
// ---- writing ------------------------------------------------------------------------------------------

const size_t CODE_MOST = 1 << 18;
void write_set(Designer& d, const std::string& s) { d.code.assign(CODE_MOST, 0); memcpy(d.code.data(), s.data(), std::min(s.size(), CODE_MOST - 1)); }
void write_read(Designer& d, Form& f) { // the text became something else: draw what it says
    const std::string t = d.code.data();
    d.own = t.compare(0, 11, "megui form ") == 0;
    d.moved2 = false;
    Form n; n.name = f.name; n.path = f.path; n.title = f.title; n.theme = f.theme; n.background = f.background; n.titlebar = f.titlebar; n.resize = f.resize; n.look = f.look; n.backdrop = f.backdrop;
    if (!form_from_code(n, t, d.trouble, d.left)) return;
    d.trouble.clear();
    const bool size = n.w != f.w || n.h != f.h;
    std::vector<std::string> names;
    for (int id : d.sel) if (FormItem* i = f.find(id)) names.push_back(i->name);
    n.clips = f.clips.empty() || !n.clips.empty() || d.own ? n.clips : f.clips; n.themed = f.themed; n.file = f.file; n.looked = f.looked;
    f = std::move(n);
    d.sel.clear();
    for (auto& s : names) if (FormItem* i = f.find(s.c_str())) d.sel.push_back(i->id);
    if (size) d.placed = false;
    d.wrote = form_text(f);
}
void write_code(Designer& d, Form& f, const Rect& area) {
    const std::string now = form_text(f);
    if (d.code.empty()) { write_set(d, now); d.wrote = now; }
    if (d.wrote != now) { // changed on the canvas, by undo, or another file was opened
        d.wrote = now;
        if (d.own) { write_set(d, now); d.trouble.clear(); d.left.clear(); } else d.moved2 = true;
    }
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_row_begin(3);
    if (mg_button_ex("Paste code", "clipboard", MG_BUTTON_ACCENT)) { const std::string s = clipboard_get(); if (!s.empty()) { write_set(d, s); write_read(d, f); } }
    mg_tooltip("Replaces the text below with what you copied");
    if (mg_button_ex("Clear", "eraser", 0)) { write_set(d, ""); d.own = false; d.left.clear(); d.trouble = "Write something, for example  button(\"Save\")"; f.items.clear(); d.wrote = form_text(f); }
    if (mg_button_ex("Example", "sparkles", 0)) { write_set(d, "window(\"Settings\", 420, 300)\n\ncard(\"Sound\", \"volume\")\n  slider(\"Volume\", 60, 0, 100)\n  toggle(\"Music\", true)\n\ncard(\"You\", \"user\")\n  input(\"Name\", hint = \"Your name\")\n  combo(\"Language\", 0, [\"English\", \"Deutsch\"])\n  row(2)\n    button(\"Cancel\")\n    button(\"Save\", \"check\", accent)\n"); write_read(d, f); }
    mg_row_end();
    const float foot = 40;
    if (mg_text_area("write", d.code.data(), (int)d.code.size(), std::max(60.f, top().bottom - top().y - foot), MG_TEXT_LINE_NUMBERS | MG_TEXT_CODE)) write_read(d, f);
    if (d.moved2) {
        mg_row_begin(2);
        mg_text_muted("You moved things by hand.");
        if (mg_button_ex("Show it as text", "edit", 0)) { write_set(d, now); d.own = true; d.moved2 = false; d.left.clear(); }
        mg_row_end();
    } else {
        const std::string s = !d.trouble.empty() ? d.trouble : std::to_string(f.items.size()) + (f.items.size() == 1 ? " control" : " controls") + (d.left.empty() ? "" : ". Not for forms, left out: " + d.left);
        text_fit(top().x + 4, top().y + 14, area.w - 8, fsz(), 0, d.trouble.empty() ? T(MG_COL_TEXT_DIM) : T(MG_COL_WARNING), s.c_str());
    }
    lay_pop();
}

void code(Designer& d, Form& f, const Rect& area) {
    lay_push(Flow::V, area, M(MG_METRIC_GAP));
    mg_row_begin(4);
    mg_combo("##language", &d.lang, LANGUAGES, (int)(sizeof LANGUAGES / sizeof *LANGUAGES));
    mg_toggle("Form inside the code", &d.embed);
    whole(d, f);
    if (d.many) { d.p.name = f.name; d.p.path = f.path; }
    std::string s = d.many ? project_code(d.p, d.lang, d.embed != 0) : form_code(f, d.lang, d.embed != 0);
    if (mg_button_ex("Copy", "copy", MG_BUTTON_ACCENT)) { clipboard_set(s); mg_notify(MG_SUCCESS, "Copied", "Paste it into your program.", 2); }
    if (has_file_dialog() && mg_button_ex("Save the code", "save", 0)) { std::string p = file_dialog(true, LANGUAGES[d.lang], ENDINGS[d.lang]); if (!p.empty()) mg_notify(form_write(p.c_str(), s) ? MG_SUCCESS : MG_ERROR, "Save the code", p.c_str(), 3); }
    mg_row_end();
    { // what to do with it, beside the code
        struct Step { const char *title, *text; };
        static const std::vector<Step> UNITY = {{"Get MeGUI", "In Unity: Window > Package Manager > + > Install package from git URL. The address is https://github.com/taithedev/MeGUI.git#unity"}, {"Save the form", "Save it into the Assets folder of your project. Unity shows it as a form."},
            {"Put it into the scene", "Select the form and press \"Create its scripts and put it into the scene\". One script shows the form, the other says what it does."}, {"Say what a control does", "Select it here, under Design, and choose \"In your game\". Copy its function from here into the second script, or write your own."},
            {"Change the form from a script", "Form.Set(\"name\", 5) writes, Form.Number(\"name\"), Form.Text(\"name\") and Form.On(\"name\") read. Names are those from the list of controls."}, {"More", "docs/unity.md has the whole way, with a door, a health bar, a shop and settings that stay."}};
        static const std::vector<Step> ROBLOX = {{"Get the plugin", "MeGUI-Plugin.rbxm from the branch luau. Put it into Studio, right-click it and choose Save as Local Plugin."}, {"Paste the form", "Copy the text of your form (Write tab), and paste it into the plugin under Forms."},
            {"Make a script", "The plugin puts MeGUI into ReplicatedStorage and writes a LocalScript."}, {"Say what a control does", "Select it here, under Design, and choose \"In your game\"."}, {"Let the server decide", "A LocalScript can be changed by the player. Coins, items and saving belong into a Script on the server that listens to a RemoteEvent."}};
        static const std::vector<Step> RUST = {{"Add the crate", "megui = { git = \"https://github.com/taithedev/MeGUI\", branch = \"rust\" }"}, {"Install CMake", "The crate builds the C++ core once. It needs CMake 3.16 and a C++ compiler."}, {"Paste this code", "Into src/main.rs, with the form file beside Cargo.toml. Or turn on \"Form inside the code\"."}, {"Start it", "cargo run"}};
        static const std::vector<Step> CSHARP = {{"This goes into a .cs file", "Never into the .megui file: that one holds only the form, and the designer writes it."}, {"The easy way in Visual Studio", "Add > New Item > MeGUI Form. It makes the form, and beside it the script with its functions."},
            {"Say what a control does", "Select it under Design and press \"Its function\" (F7). Visual Studio opens its function, and writes it first if there is none."}, {"Show the form", "In Program.cs:  new Form1().Run();  with the name of your form."}, {"Read and change controls", "Form.Text(\"name\"), Form.Number(\"name\"), Form.On(\"name\") and Form.Set(\"name\", \"new text\")."}};
        const std::vector<Step>* how = d.lang == MG_CODE_CSHARP ? &CSHARP : d.lang == MG_CODE_UNITY ? &UNITY : d.lang == MG_CODE_LUAU ? &ROBLOX : d.lang == MG_CODE_RUST ? &RUST : nullptr;
        if (how && area.w > 760) {
            const Rect side{area.r() - 292, top().y, 292, area.b() - top().y};
            lay_push(Flow::V, side, M(MG_METRIC_GAP));
            mg_panel_begin("Step by step##how", "book", side.h);
            for (size_t k = 0; k < how->size(); k++) { mg_text((std::to_string(k + 1) + ". " + (*how)[k].title).c_str()); mg_text_muted((*how)[k].text); }
            mg_panel_end();
            lay_pop();
            const Rect left{area.x, top().y, area.w - 292 - M(MG_METRIC_GAP), side.h};
            std::vector<char> t(s.begin(), s.end());
            t.push_back(0); t.push_back(0);
            lay_push(Flow::V, left, M(MG_METRIC_GAP));
            mg_text_area("code", t.data(), (int)t.size(), left.h, MG_TEXT_READ_ONLY | MG_TEXT_LINE_NUMBERS | MG_TEXT_CODE);
            lay_pop();
            lay_pop();
            return;
        }
    }
    std::vector<char> b(s.begin(), s.end());
    b.push_back(0); b.push_back(0);
    mg_text_area("code", b.data(), (int)b.size(), top().bottom - top().y, MG_TEXT_READ_ONLY | MG_TEXT_LINE_NUMBERS | MG_TEXT_CODE);
    lay_pop();
}

void dialogs(Designer& d, Form& f) {
    if (mg_modal_begin("designer new", d.inside ? "Start from a finished form" : "New form", 860)) {
        static int tab = 0; // the short list, or the gallery
        const char* const TABS[] = {"Quick start", "Gallery"};
        mg_tabs("new", TABS, 2, &tab);
        if (tab == 1) if (const Preset* p = preset_gallery("forms", true, 460)) { start_from(d, f, p->text); mg_popup_close(); }
        Rect pairOf;
        int n = 0;
        std::vector<Template> all;
        if (d.creator) all.assign(std::begin(MOVING), std::end(MOVING));
        all.insert(all.end(), std::begin(TEMPLATES), std::end(TEMPLATES));
        if (tab == 0) for (auto& t : all) {
            if (n % 2 == 0) pairOf = alloc(0, 50);
            const Rect r{pairOf.x + (n % 2 ? pairOf.w * .5f + 5 : 0.f), pairOf.y, pairOf.w * .5f - 5, 50};
            n++;
            const u64 id = widget_id(t.name);
            const Hit h = hit(id, r);
            panel(r, M(MG_METRIC_FIELD_RADIUS), mix(T(MG_COL_FIELD), fade(T(MG_COL_ACCENT), .25f), h.hover ? 1.f : 0.f), h.hover ? T(MG_COL_ACCENT) : T(MG_COL_BORDER));
            icon(t.icon, r.x + 26, r.cy(), 20, T(MG_COL_ACCENT2));
            text(r.x + 52, r.y + 17, fsz(), 1, T(MG_COL_TEXT), t.name);
            text_fit(r.x + 52, r.y + 34, r.w - 58, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), t.about);
            focus_ring(h, r, M(MG_METRIC_FIELD_RADIUS));
            if (h.click) { start_from(d, f, t.text); mg_popup_close(); }
        }
        mg_modal_end();
    }
    if (mg_modal_begin("designer page", d.many ? "Add a page" : "Pages", 860)) {
        mg_text_muted(d.many ? "Take one of these, or start with an empty one." : "Your form becomes the first page of a project. All pages are in one file, and a button can go from one to the other.");
        if (mg_button_ex("Empty page", "file-plus", MG_BUTTON_ACCENT)) { char size[64]; snprintf(size, sizeof size, "%g,%g", (double)f.w, (double)f.h); add_page(d, f, "page", "megui form 1\nform title=" + form_quote(f.title) + " size=" + size + "\n"); mg_popup_close(); }
        if (const Preset* p = preset_gallery("page", true, 420)) { std::string n; for (const char* c = p->name; *c; c++) n += (char)tolower((u8)*c); add_page(d, f, n, p->text); mg_popup_close(); }
        mg_modal_end();
    }
    if (d.many && mg_popup_begin("designer page menu", 250)) {
        const int k = std::min(d.pageOf, (int)d.p.pages.size() - 1);
        const bool fresh = d.pageFresh;
        if (d.pageFresh) { d.pageName.assign(64, 0); snprintf(d.pageName.data(), d.pageName.size(), "%s", d.p.pages[(size_t)k].name.c_str()); d.pageFresh = false; }
        mg_input_text("Name", d.pageName.data(), (int)d.pageName.size(), "", 0);
        if (fresh) { g->focus = g->last.id; g->focusVisible = false; }
        if (!fresh && !typing() && d.p.pages[(size_t)k].name != d.pageName.data()) { rename_page(d, f, k, d.pageName.data()); snprintf(d.pageName.data(), d.pageName.size(), "%s", d.p.pages[(size_t)k].name.c_str()); }
        if (k != d.p.start && mg_menu_item("Start with this page", "home", "")) d.p.start = k;
        if (k > 0 && mg_menu_item("Move to the left", "arrow-left", "")) move_page(d, k, k - 1);
        if (k + 1 < (int)d.p.pages.size() && mg_menu_item("Move to the right", "arrow-right", "")) move_page(d, k, k + 1);
        if (mg_menu_item("Duplicate##page", "copy", "")) { const std::string n = d.p.pages[(size_t)k].name, t = form_text(f); add_page(d, f, n, t); }
        if (d.p.pages.size() > 1 && mg_menu_item("Delete##page", "trash", "")) { const Page gone = d.p.pages[(size_t)k]; remove_page(d, f, k); mg_notify(MG_INFO, "Page deleted", (gone.name + " is gone from the project.").c_str(), 3); }
        mg_separator();
        edit_text("Title of the project", d.p.title);
        const char* const HOW[] = {"fade", "slide", "rise", "none"}; const char* const SAID[] = {"Fade", "Slide", "Rise", "No movement"};
        int how = 0;
        for (int q = 0; q < 4; q++) if (d.p.change == HOW[q]) how = q;
        if (mg_combo("Pages change with", &how, SAID, 4)) d.p.change = HOW[how];
        mg_popup_end();
    }
    own_studio(f);
    if (mg_modal_begin("designer ai", "AI", 640)) {
        const char* const HOW[] = {"Programs on this computer", "Your own key", "By hand"};
        if (mg_tabs("ai how", HOW, 3, &d.aiTab)) d.aiLooked = -10;
        if (d.aiTab == 0) {
            mg_text_muted("These programs get tools to read, change and look at the forms in one folder. What they do appears here at once, and Ctrl+Z takes it back.");
            if (g->time - d.aiLooked > 2 || g->time < d.aiLooked) { d.aiLooked = g->time; d.programs = ai_programs(); } // somebody may install one meanwhile
            const std::string exe = program_beside("megui_mcp"), dir = ai_folder(f.path);
            bool any = false;
            for (auto& p : d.programs) if (p.here) {
                any = true;
                const Rect r = alloc(0, 50);
                panel(r, M(MG_METRIC_FIELD_RADIUS), T(MG_COL_FIELD), T(MG_COL_BORDER));
                icon(p.icon.c_str(), r.x + 24, r.cy(), 20, T(p.connected && !p.gone ? MG_COL_ACCENT2 : MG_COL_TEXT_DIM));
                text_fit(r.x + 48, r.y + 17, r.w - 190, fsz(), 1, T(MG_COL_TEXT), p.title.c_str());
                text_fit(r.x + 48, r.y + 34, r.w - 190, fsz() - 1.5f, 0, T(p.gone ? MG_COL_WARNING : MG_COL_TEXT_DIM), p.gone ? "Connected with a MeGUI that is gone. Connect it again" : p.connected ? p.then.c_str() : "Found");
                lay_push(Flow::V, {r.r() - 132, r.y + 8, 122, 34}, 0);
                std::string err;
                const bool off = p.connected && !p.gone;
                if (mg_button_ex(((off ? "Disconnect##" : "Connect##") + p.id).c_str(), off ? "x" : "plug", off ? MG_BUTTON_GHOST : MG_BUTTON_ACCENT)) {
                    if (off ? ai_disconnect(p.id, err) : ai_connect(p.id, exe, dir, err)) mg_notify(MG_SUCCESS, off ? "Disconnected" : "Connected", off ? p.title.c_str() : p.then.c_str(), 5);
                    else mg_notify(MG_ERROR, "Not connected", err.c_str(), 8);
                    d.aiLooked = -10;
                }
                lay_pop();
            }
            if (!any) mg_alert("No program with an AI was found", "Install Claude or Codex, or use a key of your own.", MG_INFO, nullptr);
            else mg_text_muted(("They work in the folder " + dir + (f.path.empty() ? ". Save your form there, or save it first and connect then." : "")).c_str());
        } else if (d.aiTab == 1) {
            Assist& a = assist();
            const char* const WHO[] = {"Claude", "Another one"};
            if (mg_tabs("ai key", WHO, 2, &a.who)) { a.key.clear(); a.model = a.who ? "" : "claude-opus-5-6"; a.keep = false; }
            if (a.who == Assist::OTHER) edit_text("Address", a.address, "https://api.example.com/v1 or http://localhost:11434/v1");
            std::vector<char> key(a.key.begin(), a.key.end());
            key.resize(std::max<size_t>(key.size() + 1, 400), 0);
            if (mg_input_text("Key", key.data(), (int)key.size(), a.who ? "Not needed for a model on this computer" : "sk-ant-...", MG_TEXT_PASSWORD)) { a.key = key.data(); while (!a.key.empty() && (u8)a.key.back() <= 32) a.key.pop_back(); }
            edit_text("Model", a.model, "The name of the model");
            int keep = a.keep;
            if (mg_toggle("Remember the key on this computer", &keep)) { a.keep = keep != 0; if (!assist_keep()) mg_notify(MG_ERROR, "Not kept", "The file cannot be written", 4); }
            mg_separator();
            edit_area_of("What should change?", d.wishText, 84);
            mg_text_muted("Your form and this text go to the address above, and the owner of the key pays for it.");
            if (assist_busy()) {
                mg_row_begin(2); mg_text_muted("Working on it ..."); if (mg_button("Stop##assist")) assist_forget(); mg_row_end();
            } else {
                mg_disabled_begin(d.wishText.empty() || (a.key.empty() && a.who == Assist::CLAUDE));
                if (mg_button_ex("Change my form", "sparkles", MG_BUTTON_ACCENT)) {
                    commit(d, f, true);
                    assist_keep();
                    if (!assist_ask(form_text(f), d.wishText)) mg_notify(MG_ERROR, "It cannot start", mg_error(), 5);
                    d.asked = f.name; d.askedPage = d.page;
                }
                mg_disabled_end();
            }
        } else {
            mg_text_muted("For a program that is not in the list, or settings you keep in your project.");
            static int who = 0;
            const char* const WHO[] = {"Claude", "ChatGPT", "Gemini", "Copilot"};
            mg_tabs("ai", WHO, 4, &who);
            const std::string exe = program_beside("megui_mcp"), dir = f.path.empty() ? "C:/your/project" : f.path.find_last_of("/\\") == f.path.npos ? "." : f.path.substr(0, f.path.find_last_of("/\\"));
            auto js = [](const std::string& s) { std::string o; for (char c : s) { if (c == '\\' || c == '"') o += '\\'; o += c; } return o; };
            const std::string run = "-- \"" + exe + "\" --folder \"" + dir + "\"", args = "\"command\": \"" + js(exe) + "\", \"args\": [\"--folder\", \"" + js(dir) + "\"]";
            const std::string text = who == 0 ? "claude mcp add megui " + run : who == 1 ? "codex mcp add megui " + run : who == 2 ? "{ \"mcpServers\": { \"megui\": { " + args + " } } }" : "{ \"servers\": { \"megui\": { \"type\": \"stdio\", " + args + " } } }";
            const char* const WHERE[] = {"Run this once in a terminal, for Claude Code. For Claude on the desktop, the settings have a file for it: Settings, Developer, Edit config.", "Run this once in a terminal. ChatGPT works on files through Codex, in the terminal or your editor.", "Put this in the file .gemini/settings.json of your project, for the Gemini CLI.", "Put this in the file .vscode/mcp.json of your project for Visual Studio Code, or in .mcp.json beside the solution for Visual Studio."};
            mg_text_muted(WHERE[who]);
            std::vector<char> b(text.begin(), text.end());
            b.push_back(0); b.push_back(0);
            mg_text_area("ai text", b.data(), (int)b.size(), 92, MG_TEXT_READ_ONLY | MG_TEXT_CODE);
            if (f.path.empty()) mg_alert("Save your form first", "Then the folder is right.", MG_INFO, nullptr);
            if (exe.find('/') == exe.npos && exe.find('\\') == exe.npos) mg_alert("megui_mcp was not found", "It belongs into the folder of this program. Write the whole path to it.", MG_WARNING, nullptr);
            if (mg_button_ex("Copy##ai", "copy", MG_BUTTON_ACCENT)) { clipboard_set(text); mg_notify(MG_SUCCESS, "Copied", "", 2); }
        }
        mg_modal_end();
    }
    if (mg_modal_begin("designer blocks", "Blocks", 860)) {
        if (const Preset* p = preset_gallery("blocks", false, 500)) {
            Form c;
            std::string err;
            if (form_parse(c, p->text, err)) insert_below(d, f, c);
            mg_popup_close();
        }
        mg_modal_end();
    }
    { std::string t; if (market_dialog(whole(d, f), t)) { d.incoming = t; d.mineNow = false; if (d.inside) act(d, f, "take"); else ask(d, f, "take"); } }
    if (const std::string code = account_joining(); !code.empty()) { snprintf(d.invitation.data(), d.invitation.size(), "%s", code.c_str()); d.feed.clear(); ask(d, f, "join"); }
    { std::string t; if (account_dialog(whole(d, f), f.title, t)) { d.incoming = t; d.mineNow = true; if (d.inside) act(d, f, "take"); else ask(d, f, "take"); } }
    if (mg_modal_begin("designer pro", "MeGUI Pro", 460)) {
        static std::vector<char> typed(1024);
        const bool on = mg_pro() != 0;
        const Rect top_ = alloc(0, 96);
        effect("aurora", top_, M(MG_METRIC_CARD_RADIUS), 1);
        text(top_.x + 20, top_.y + 34, 26, 1, {1, 1, 1, 1}, on ? "Pro is on" : MG_PRO_PRICE);
        const int until = mg_pro_until();
        text(top_.x + 20, top_.y + 64, fsz(), 0, {1, 1, 1, .85f}, !on ? "For people who make a lot of forms" : until ? ("Until " + std::to_string(until / 10000) + "-" + std::to_string(until / 100 % 100 + 100).substr(1) + "-" + std::to_string(until % 100 + 100).substr(1)).c_str() : "It never ends");
        for (const char* t : {"users|5 people in one form at the same time|Everywhere, and in the Hub too", "star|More icons|For games, tools, food, weather and more", "volume|More sounds|For buttons, messages and games"}) {
            const std::string s = t; const size_t a = s.find('|'), b = s.rfind('|');
            const Rect r = alloc(0, 40);
            icon(s.substr(0, a).c_str(), r.x + 14, r.cy(), 20, T(MG_COL_ACCENT2));
            text(r.x + 38, r.y + 12, fsz(), 1, T(MG_COL_TEXT), s.substr(a + 1, b - a - 1).c_str());
            text_fit(r.x + 38, r.y + 29, r.w - 40, fsz() - 1.5f, 0, T(MG_COL_TEXT_DIM), s.substr(b + 1).c_str());
        }
        if (on && !mg_pro_pack()) mg_text_muted("This copy was built without the icons and sounds of Pro. They are in the download for Pro.");
        if (account_on()) { if (mg_button_ex(on ? "Your account" : "Use a code for Pro", "user", on ? 0 : MG_BUTTON_ACCENT)) { mg_popup_close(); account_open(ACCOUNT_PRO); } }
        else if (!on && mg_button_ex("Sign in or make an account", "user", MG_BUTTON_ACCENT)) { mg_popup_close(); account_open(ACCOUNT_PRO); }
        if (on && !account_on()) { if (mg_button_ex("Take the license off this computer", "log-out", MG_BUTTON_GHOST)) mg_pro_forget(); }
        else if (!on && !account_on()) {
            if (*MG_PRO_SHOP) { if (mg_button_ex("Get MeGUI Pro", "star", MG_BUTTON_ACCENT)) mg_open_link(MG_PRO_SHOP); }
            mg_input_text("Or a license, for a computer without the internet", typed.data(), (int)typed.size(), "MEGUI-...", 0);
            mg_row_begin(2);
            if (mg_button_ex("Paste##license", "clipboard", 0)) snprintf(typed.data(), typed.size(), "%s", std::string(clipboard_get()).substr(0, 1000).c_str());
            if (mg_button_ex("Unlock", "lock", 0)) {
                if (!mg_pro_unlock(typed.data())) mg_notify(MG_WARNING, "That did not work", mg_error(), 6);
                else { if (!mg_pro_keep()) mg_notify(MG_WARNING, "Pro is on", "The license could not be saved, so you need it again next time.", 6); else mg_notify(MG_SUCCESS, "Pro is on", "Thank you!", 4); mg_burst("confetti", g->mx, g->my); std::fill(typed.begin(), typed.end(), (char)0); }
            }
            mg_row_end();
        }
        mg_text_muted("Your own programs never need a license.");
        mg_modal_end();
    }
    if (mg_modal_begin("designer unsaved", "Save your changes?", 380)) {
        mg_text_muted("The form has changes that are not saved yet.");
        mg_row_begin(3);
        if (mg_button_ex("Save", "save", MG_BUTTON_ACCENT)) { mg_popup_close(); if (save(d, f, false)) act(d, f, d.wish); }
        if (mg_button_ex("Do not save", "", MG_BUTTON_DANGER)) { mg_popup_close(); act(d, f, d.wish); }
        if (mg_button("Cancel")) mg_popup_close();
        mg_row_end();
        mg_modal_end();
    }
    if (mg_modal_begin("designer path", d.saveAs ? "Save the form" : "Open a form", 460)) {
        mg_input_text("File", d.path.data(), (int)d.path.size(), "form.megui", 0);
        mg_row_begin(2);
        if (mg_button_ex(d.saveAs ? "Save" : "Open", "check", MG_BUTTON_ACCENT)) { mg_popup_close(); if (d.saveAs) save_to(d, f, d.path.data()); else open_path(d, f, d.path.data()); }
        if (mg_button("Cancel")) mg_popup_close();
        mg_row_end();
        mg_modal_end();
    }
    if (mg_modal_begin("designer share", "Work together", 470)) {
        const char* const name = f.name.c_str();
        const int state = collab_state(f.name);
        if (state == MG_COLLAB_OFF) {
            const char* const REACH[] = {"My network", "Everywhere", "This computer"};
            mg_text_muted(("Up to " + std::string(mg_pro() ? "5" : (d.creator && !d.inside) || d.reach == 1 ? "3" : "4") + " people edit this form at the same time and see what the others do. Everything is encrypted.").c_str());
            mg_input_text("Your name", d.nick.data(), (int)d.nick.size(), "What the others see", 0);
            mg_separator();
            mg_text("Who can join");
            mg_tabs("reach", REACH, 3, &d.reach);
            if (d.reach == 1) {
                mg_toggle("Meet at a relay", &d.byRelay);
                if (d.byRelay) mg_input_text("Relay", d.relay.data(), (int)d.relay.size(), "relay.example.com", 0);
                mg_text_muted(d.byRelay ? "For routers that let nobody in. Somebody runs the program megui_relay on a server. It passes everything on and cannot read it." : "Your router is asked to open one port to this computer while you share. Whoever connects still needs the invitation.");
            }
            if (mg_button_ex("Share this form", "share", MG_BUTTON_ACCENT)) { d.feed.clear(); const unsigned up = d.creator && !d.inside ? MG_COLLAB_UP_TO_3 : 0; if (!(d.reach == 1 && d.byRelay ? mg_collab_host_relay(name, d.nick.data(), d.relay.data(), up) : mg_collab_host(name, d.nick.data(), 0, up | (d.reach == 1 ? MG_COLLAB_INTERNET : d.reach == 2 ? MG_COLLAB_THIS_COMPUTER : 0)))) mg_notify(MG_ERROR, "Cannot share", mg_error(), 6); }
            mg_separator();
            mg_input_text("Invitation", d.invitation.data(), (int)d.invitation.size(), "What the host sent you", 0);
            mg_row_begin(2);
            if (mg_button_ex("Paste##invitation", "clipboard", 0)) snprintf(d.invitation.data(), d.invitation.size(), "%s", std::string(clipboard_get()).substr(0, 200).c_str());
            if (mg_button_ex("Join", "log-in", 0)) { d.feed.clear(); mg_popup_close(); ask(d, f, "join"); }
            mg_row_end();
            if (*mg_collab_message(name)) mg_alert("", mg_collab_message(name), MG_WARNING, nullptr);
            mg_text_muted("Joining replaces the form you have open.");
        } else if (state == MG_COLLAB_CONNECTING) {
            mg_text("Connecting ...");
            if (mg_button("Cancel##joining")) mg_collab_leave(name);
        } else {
            if (state == MG_COLLAB_HOSTING) {
                const std::string v = mg_collab_invitation(name);
                mg_text_muted("Send this to the others. Whoever has it can change the form.");
                const Rect r = alloc(0, 40);
                panel(r, M(MG_METRIC_FIELD_RADIUS), T(MG_COL_FIELD), T(MG_COL_BORDER));
                text_fit(r.x + 12, r.cy(), r.w - 24, fsz(), 1, T(v.empty() ? MG_COL_TEXT_DIM : MG_COL_TEXT), v.empty() ? d.byRelay ? "Calling the relay ..." : "Asking the router ..." : v.c_str());
                if (*mg_collab_message(name)) mg_alert("", mg_collab_message(name), MG_WARNING, nullptr);
                if (!v.empty() && mg_button_ex("Copy the invitation", "copy", MG_BUTTON_ACCENT)) { clipboard_set(v); mg_notify(MG_SUCCESS, "Copied", "Send it to the others.", 2); }
                if (!v.empty() && account_on()) {
                    mg_row_begin(2);
                    mg_input_text("##invite who", d.friendly.data(), (int)d.friendly.size(), "Name of their account", 0);
                    mg_disabled_begin(strlen(d.friendly.data()) < 3);
                    if (mg_button_ex("Invite by name", "user", 0)) { account_invite(d.friendly.data(), v, f.title); d.friendly[0] = 0; }
                    mg_disabled_end();
                    mg_row_end();
                    mg_text_muted("It waits in their account. The server of the accounts sees this invitation, the relay does not.");
                }
            }
            mg_text_muted(("Members, " + std::to_string(collab_members(f.name).size()) + " of " + std::to_string(collab_most(f.name))).c_str());
            people(d, f);
            top().y += 8;
            int tab = d.history;
            const char* const WHAT[] = {"What happened", "Steps of the team"};
            if (mg_tabs("happened", WHAT, 2, &tab)) d.history = tab != 0;
            if (d.history) {
                mg_row_begin(2);
                mg_disabled_begin(d.team.empty());
                if (mg_button_ex("Undo for the team", "rotate-left", 0)) team_undo(d, f);
                mg_disabled_end();
                mg_disabled_begin(d.teamRedo.empty());
                if (mg_button_ex("Redo for the team", "rotate-right", 0)) team_redo(d, f);
                mg_disabled_end();
                mg_row_end();
                if (d.team.empty()) mg_text_muted("Whatever anybody changes is listed here, and anybody can go back to any of it.");
                int to = -1;
                mg_scroll_begin("team steps", 150);
                for (size_t k = d.team.size(); k-- > 0;) {
                    const Team& q = d.team[k];
                    const Rect r = alloc(0, 24);
                    top().y -= top().gap - 1;
                    const u64 id = hash(hash_id("team step"), std::to_string(k).c_str());
                    const Hit h = hit(id, r, false);
                    if (h.hover) rect(r, 6, fade(T(MG_COL_TEXT), .07f));
                    circle(r.x + 8, r.cy(), 4, member_color(q.id));
                    const char* const back = "Back to before";
                    const float w = h.hover ? text_w(back, nullptr, fsz() - 1.5f, 0) + 10 : 0;
                    text_fit(r.x + 20, r.cy(), r.w - 24 - w, fsz() - 1, 0, T(k + 1 == d.team.size() ? MG_COL_TEXT : MG_COL_TEXT_DIM), (q.who + ": " + q.what).c_str());
                    if (h.hover) text(r.r() - w, r.cy(), fsz() - 1.5f, 0, T(MG_COL_ACCENT2), back);
                    if (h.click) to = (int)k;
                }
                mg_scroll_end();
                if (to >= 0) { commit(d, f, true); team_go(d, f, std::string(d.team[(size_t)to].from)); }
            }
            if (!d.history && !d.feed.empty()) {
                for (size_t k = d.feed.size() > 6 ? d.feed.size() - 6 : 0; k < d.feed.size(); k++) {
                    const Said& q = d.feed[k];
                    const Rect r = alloc(0, 20);
                    top().y -= top().gap - 1;
                    circle(r.x + 8, r.cy(), 4, q.id < 0 ? T(MG_COL_TEXT_DIM) : member_color(q.id));
                    text_fit(r.x + 20, r.cy(), r.w - 20, fsz() - 1, 0, T(MG_COL_TEXT_DIM), (q.who.empty() ? q.what : q.who + ": " + q.what).c_str());
                }
                top().y += 8;
            }
            if (mg_button_ex(state == MG_COLLAB_HOSTING ? "Stop for everybody" : "Leave", "log-out", MG_BUTTON_DANGER)) { mg_collab_leave(name); mg_popup_close(); }
        }
        mg_modal_end();
    }
    if (mg_popup_begin("designer text", 280)) {
        if (FormItem* i = f.find(d.textOf)) if (std::string* t = text_of(*i)) {
            const bool many = t == &i->items || i->kind == F_MARKDOWN || i->kind == F_LABEL;
            if (d.textFresh) { d.text.assign(t->size() + 4096, 0); memcpy(d.text.data(), t->c_str(), t->size()); }
            if (many) mg_text_area("##direct", d.text.data(), (int)d.text.size(), 100, 0); else mg_input_text("##direct", d.text.data(), (int)d.text.size(), "Text", 0);
            const bool fresh = d.textFresh;
            if (fresh) { g->focus = g->last.id; g->focusVisible = d.textFresh = false; d.textAt = g->frame; }
            if (*t != d.text.data()) *t = d.text.data();
            if (!many && g->frame > d.textAt + 2 && !typing()) mg_popup_close(); // Enter
        } else mg_popup_close();
        mg_popup_end();
    }
    if (mg_popup_begin("designer problems", 330)) {
        const auto p = problems(d, f);
        int n = 0;
        for (auto& q : p) if (n++ < 12 && mg_menu_item((q.text + "##" + std::to_string(n)).c_str(), "warning", "")) { d.sel = {q.id}; for (int k = q.id; k;) { FormItem *c = f.find(k), *b = c ? f.find(c->parent) : nullptr; if (b && b->kind == F_TABS) b->num[0] = (float)c->page; k = b ? b->id : 0; } }
        if (p.size() > 12) mg_text_muted(("and " + std::to_string(p.size() - 12) + " more").c_str());
        if (p.empty()) mg_text_muted("All is well.");
        mg_popup_end();
    }
    if (mg_popup_begin("creator key", 210)) {
        if (mg_menu_item("Copy", "copy", "Ctrl+C")) { keys_copy(d, f); d.a.fresh = true; }
        if (mg_menu_item("Go to its time", "clock", "") && !d.a.keys.empty()) d.a.t = d.a.keys[0].t;
        mg_separator();
        const char* const HOW[] = {"Even", "Starts slowly", "Ends slowly", "Smooth", "Overshoots", "Like rubber", "Bounces", "Jumps"};
        for (int k = 0; k < 8; k++) if (mg_menu_item(HOW[k], "activity", "")) for (auto& q : d.a.keys) if (AnimKey* a = key_find(f, d.a.clip, q)) a->ease = k;
        mg_separator();
        if (mg_menu_item("Delete##key", "trash", "Del")) keys_remove(d, f);
        mg_popup_end();
    }
    if (mg_modal_begin("designer element", "An element of your own", 420)) {
        mg_text_muted("These controls stay together under one name. You find them on top of the list on the left, in every form.");
        mg_input_text("Name", d.elementName.data(), (int)d.elementName.size(), "Player card", 0);
        Form c; std::string err;
        if (form_parse(c, d.element.c_str(), err)) { c.w = c.h = 40; for (auto& i : c.items) if (!i.parent) { const Rect r = form_box(i); c.w = std::max(c.w, r.r()); c.h = std::max(c.h, r.b()); } form_mini(c, alloc(0, 150), false); }
        const std::string n = d.elementName.data();
        const auto own = own_elements();
        const bool there = std::any_of(own.begin(), own.end(), [&](const OwnElement& e) { return e.name == n; });
        if (there) mg_text_muted("You have one with this name. It is replaced.");
        mg_disabled_begin(n.empty());
        if (mg_button_ex(there ? "Replace it" : "Keep it", "bookmark", MG_BUTTON_ACCENT)) {
            if (own_element_keep(n, d.element)) { mg_notify(MG_SUCCESS, "Kept", (n + " is on top of the list on the left").c_str(), 3); mg_popup_close(); }
            else mg_notify(MG_ERROR, "Not kept", mg_error(), 5);
        }
        mg_disabled_end();
        mg_modal_end();
    }
    if (mg_popup_begin("designer menu", 230)) {
        const bool any = !d.sel.empty();
        if (any && mg_menu_item("Cut", "x", "Ctrl+X")) { clipboard_set(copy_text(d, f)); remove_selected(d, f); }
        if (any && mg_menu_item("Copy", "copy", "Ctrl+C")) clipboard_set(copy_text(d, f));
        if (mg_menu_item("Paste", "clipboard", "Ctrl+V")) paste(d, f, clipboard_get());
        if (any && mg_menu_item("Duplicate", "copy", "Ctrl+D")) paste(d, f, copy_text(d, f));
        if (any) mg_separator();
        if (any && mg_menu_item("To the front", "arrow-up", "")) reorder(d, f, true);
        if (any && mg_menu_item("To the back", "arrow-down", "")) reorder(d, f, false);
        if (any && mg_menu_item("Into a card", "square", "Ctrl+G")) wrap_in_card(d, f);
        if (any && mg_menu_item("Keep as my element", "bookmark", "")) keep_element(d, f);
        FormItem* on = any ? f.find(d.sel.back()) : nullptr;
        if (on && on->kind == F_CARD && mg_menu_item("Out of the card", "layers", "Ctrl+Shift+G")) unwrap(d, f);
        if (on && f.find(on->id) && mg_menu_item(on->locked ? "Unlock" : "Lock in place", on->locked ? "unlock" : "lock", "Ctrl+L")) lock(d, f);
        if (any && mg_menu_item("Delete", "trash", "Del")) remove_selected(d, f);
        mg_popup_end();
    }
}

void everything(Designer& d, Form& f, bool inside) { // Ctrl+K
    if (!mg_palette_begin("Add a control, or find something to do")) return;
    const bool any = !d.sel.empty();
    if (!inside && mg_palette_item("New form", "file-plus", "Ctrl+N")) ask(d, f, "new");
    if (inside && !d.many && mg_palette_item("Templates: start from a finished form", "file-plus", "")) act(d, f, "new");
    if (!inside && mg_palette_item("Open", "folder", "Ctrl+O")) ask(d, f, "open");
    if (!inside && mg_palette_item("Save", "save", "Ctrl+S")) save(d, f, false);
    if (mg_palette_item("Blocks: sign in, cards, charts and more", "layers", "Ctrl+B")) mg_modal_open("designer blocks");
    if (mg_palette_item("Add a page", "file-plus", "")) mg_modal_open("designer page");
    if (d.many) for (int k = 0; k < (int)d.p.pages.size(); k++) if (mg_palette_item(("Page: " + d.p.pages[(size_t)k].name).c_str(), "file", "")) { open_page(d, f, k); break; }
    if (mg_palette_item("Make a background", "sparkles", "")) own_studio_open(0);
    if (mg_palette_item("Make a theme", "palette", "")) own_studio_open(1);
    if (mg_palette_item("MeGUI Pro", "gem", "")) mg_modal_open("designer pro");
    if (mg_palette_item(account_on() ? "Your account and your forms online" : "Sign in or make an account", "user", "")) account_open(ACCOUNT_FORMS);
    if (mg_palette_item("Connect an AI: Claude, ChatGPT, Gemini, Copilot", "robot", "")) mg_modal_open("designer ai");
    if (mg_palette_item("Marketplace: forms of others", "store", "")) market_open(false);
    if (mg_palette_item("Share this form in the marketplace", "upload", "")) market_open(true);
    if (mg_palette_item("Work together", "users", "")) mg_modal_open("designer share");
    const char* const M4[] = {"Design", "Write", "Preview", "Code", "Animate"}; const char* const I4[] = {"edit", "code", "play", "file-text", "film"};
    for (int k = 0; k < (d.creator ? 5 : 4); k++) if (mg_palette_item((std::string("Go to: ") + M4[k]).c_str(), I4[k], "")) d.mode = k;
    if (mg_palette_item("Undo", "rotate-left", "Ctrl+Z")) undo_step(d, f);
    if (mg_palette_item("Redo", "rotate-right", "Ctrl+Y")) redo_step(d, f);
    if (mg_palette_item("Show the whole form", "maximize", "")) d.placed = false;
    if (any && mg_palette_item("Duplicate", "copy", "Ctrl+D")) paste(d, f, copy_text(d, f));
    if (any && mg_palette_item("Into a card", "square", "Ctrl+G")) wrap_in_card(d, f);
    if (any && mg_palette_item("Lock or unlock", "lock", "Ctrl+L")) lock(d, f);
    if (any && mg_palette_item("To the front", "arrow-up", "")) reorder(d, f, true);
    if (any && mg_palette_item("To the back", "arrow-down", "")) reorder(d, f, false);
    if (any && mg_palette_item("Delete", "trash", "Del")) remove_selected(d, f);
    if (d.creator && any) for (auto& m : MOVES) if (mg_palette_item((std::string("Move: ") + m.name + " (" + m.group + ")").c_str(), m.icon, "")) { d.mode = ANIMATE; move_apply(d, f, m); }
    for (int k = 0; k < F_KIND_COUNT; k++) if (mg_palette_item((std::string("Add: ") + FORM_KINDS[k].title).c_str(), FORM_KINDS[k].icon, "")) { d.mode = 0; add_at(d, f, k, 0, 0, true); }
    for (int k = 0; k < mg_theme_count(); k++) if (mg_palette_item((std::string("Theme of the form: ") + mg_theme_name(k)).c_str(), "palette", "")) f.theme = mg_theme_name(k);
    for (int k = 0; k < mg_background_count(); k++) if (mg_palette_item((std::string("Background: ") + mg_background_name(k)).c_str(), "image", "")) f.background = mg_background_name(k);
    mg_palette_end();
}

} // namespace

bool mg::designer_whole(const char* form, std::string& text) {
    auto it = all().find(form ? form : "");
    Form* f = it == all().end() || !it->second.many ? nullptr : form_get(form);
    if (!f) return false;
    text = whole(it->second, *f);
    return true;
}
void mg::designer_forget(const char* form) { auto it = all().find(form ? form : ""); if (it != all().end()) it->second.many = false; }

extern "C" int mg_designer(const char* form, unsigned flags) {
    if (!g || g->win || !form) return 0;
    Designer& d = all()[form];
    if (Project* p = project_get(form)) { // somebody loaded a project into it
        mg_project_source(form);
        const std::string t = project_text(*p), path = p->path;
        mg_project_free(form);
        d.form = form;
        begin(d, form_make(form), t, path);
        if (!path.empty()) form_read(path.c_str(), d.disk);
    }
    if (!form_get(form)) begin(d, form_make(form), flags & MG_DESIGNER_CREATOR ? MOVING[0].text : TEMPLATES[1].text, "");
    Form& f = *form_get(form);
    if (d.form.empty()) { d.form = form; d.last = d.seen = d.saved = form_text(f); d.disk = f.file; }
    const bool inside = (flags & MG_DESIGNER_INSIDE) != 0; // the program around it has the file
    d.inside = inside;
    d.scripts = (flags & MG_DESIGNER_SCRIPTS) != 0;
    d.creator = (flags & MG_DESIGNER_CREATOR) != 0;
    if (!d.creator && d.mode == ANIMATE) d.mode = 0;
    flags &= ~(unsigned)(MG_DESIGNER_INSIDE | MG_DESIGNER_SCRIPTS | MG_DESIGNER_CREATOR);
    bool wants = false;
    const std::string before = d.saved;
    const bool plain = g->plain;
    g->plain = true; // the designer has its own undo
    hear(d, f);
    if (!inside) watch(d, f);
    assisted(d, f);
    if (d.many && collab_state(f.name) == MG_COLLAB_JOINED) { d.many = false; f.path.clear(); } // it is the form of somebody else now
    d.me.pointer = false;
    clean(d, f);
    if (mg_window_begin("MeGUI Designer", 1180, 760, flags)) {
        const bool dirty = !inside && whole(d, f) != d.saved;
        mg_header_begin();
        mg_title(d.creator && !inside ? "Hub" : "Designer", inside ? (f.name + "  \xE2\x80\xA2  MeGUI " + mg_version()).c_str() : (short_name(f) + (dirty ? "  \xE2\x80\xA2  changed" : "")).c_str());
        if (!inside && mg_button_ex("New", "file-plus", MG_BUTTON_GHOST)) ask(d, f, "new");
        if (!inside && mg_button_ex("Open", "folder", MG_BUTTON_GHOST)) ask(d, f, "open");
        if (!inside && mg_button_ex("Save", "save", dirty ? MG_BUTTON_ACCENT : MG_BUTTON_GHOST)) save(d, f, false);
        if (inside && !d.many) { const char* const TIP = "Templates: start from a finished form. Ctrl+Z brings yours back"; if (g->w < 960) { if (mg_icon_button("templates", "file-plus", TIP)) act(d, f, "new"); } else { if (mg_button_ex("Templates", "file-plus", MG_BUTTON_GHOST)) act(d, f, "new"); mg_tooltip(TIP); } }
        if (d.scripts) { if (mg_button_ex("Scripts", "code", MG_BUTTON_GHOST)) d.out = "scripts"; mg_tooltip(d.inside ? "Opens the script of this form: what its controls do (F7)" : "Creates or opens the scripts of this form"); }
        if (d.creator && !inside && d.newer.empty()) d.newer = version_found();
        if (!d.newer.empty()) { if (mg_button_ex(("Get " + d.newer).c_str(), "download", MG_BUTTON_ACCENT)) mg_open_link("https://github.com/taithedev/MeGUI/releases/latest"); mg_tooltip("A newer MeGUI Hub is out. Yours keeps working"); }
        const char* const M4[] = {"Design", "Write", "Preview", "Code"}; const char* const M5[] = {"Design", "Animate", "Write", "Preview", "Code"}; const int AT[] = {0, ANIMATE, 1, 2, 3};
        if (d.creator) { int at = 0; for (int k = 0; k < 5; k++) if (AT[k] == d.mode) at = k; if (mg_tabs("mode", M5, 5, &at)) d.mode = AT[at]; } else mg_tabs("mode", M4, 4, &d.mode);
        if (d.shown != d.mode) { d.placed = false; d.shown = d.mode; d.a.playing = false; d.a.t = 1e6f; d.a.rec = 0; d.pen = 0; }
        mg_header_right();
        { // the account: a face, or a way in
            const Rect r = alloc(34, 30);
            const u64 id = hash_id("account");
            const Hit h = hit(id, r);
            if (account_on()) face(account_name(), r.cx(), r.cy(), h.hover ? 29.f : 27.f, mg_pro() ? 1 : 0), badge(account_badge(), r.cx() + 5, r.cy() - 9, 13);
            else { if (h.hover) circle(r.cx(), r.cy(), 15, fade(T(MG_COL_TEXT), .1f)); icon("user-circle", r.cx(), r.cy(), 21, h.hover ? T(MG_COL_TEXT) : T(MG_COL_TEXT_DIM)); }
            focus_ring(h, r, 15);
            set_last(id, r, h.hover);
            mg_tooltip(account_on() ? (account_name() + ": your forms online").c_str() : "Sign in: your forms on every computer");
            if (h.click) account_open(ACCOUNT_FORMS);
        }
        const int together = collab_state(f.name);
        if (together == MG_COLLAB_HOSTING || together == MG_COLLAB_JOINED) {
            auto& all = collab_members(f.name);
            const float step = 21, w = step * (float)all.size() + 9;
            const Rect r = alloc(w, 30);
            const u64 id = hash_id("members");
            const Hit h = hit(id, r, false);
            for (size_t k = 0; k < all.size(); k++) { const Col c = member_color(all[k].id); const float x = r.x + 15 + step * (float)k; circle(x, r.cy(), 15, T(MG_COL_WINDOW)); face(all[k].name, x, r.cy(), 27, 0, &c); }
            if (h.click) mg_modal_open("designer share");
            set_last(id, r, h.hover);
            mg_tooltip("Who is here");
        }
        if (mg_button_ex(together ? "Shared" : "Share", together ? "users" : "user-plus", MG_BUTTON_GHOST)) mg_modal_open("designer share");
        mg_tooltip("Work on this form with others, wherever they are");
        const bool shared = together == MG_COLLAB_HOSTING || together == MG_COLLAB_JOINED;
        if (shared) {
            mg_disabled_begin(d.team.empty());
            if (mg_icon_button("team undo", "users", d.team.empty() ? "Undo for the team: nothing yet" : ("Undo for the team: " + d.team.back().who + ", " + d.team.back().what + " (Ctrl+Alt+Z)").c_str())) team_undo(d, f);
            mg_disabled_end();
        }
        if (mg_icon_button("undo", "rotate-left", shared ? "Undo what you did (Ctrl+Z)" : "Undo (Ctrl+Z)")) undo_step(d, f);
        if (mg_icon_button("redo", "rotate-right", shared ? "Redo what you did (Ctrl+Y)" : "Redo (Ctrl+Y)")) redo_step(d, f);
        if (mg_icon_button("grid", d.snap ? "grid" : "grid-dots", d.snap ? "Grid: on" : "Grid: off")) d.snap = !d.snap;
        if (mg_icon_button("fit", "maximize", "Show the whole form")) d.placed = false;
        if (!inside && flags & MG_WINDOW_FILL && mg_window_controls() && whole(d, f) != d.saved) { g->wantClose = false; ask(d, f, "close"); }
        mg_header_end();
        if (!typing()) {
            if (collab_state(f.name) != MG_COLLAB_OFF) { if (take_key('Z', 6)) team_undo(d, f); if (take_key('Y', 6)) team_redo(d, f); }
            if (take_key('Z', 2)) undo_step(d, f);
            if (take_key('Y', 2) || take_key('Z', 3)) redo_step(d, f);
        }
        if (d.scripts && (take_key(301, 0) || (d.inside && take_key(296, 0)))) { const FormItem* i = d.sel.size() == 1 ? f.find(d.sel[0]) : nullptr; d.out = i && *form_gives(*i) ? "function " + long_name(d, *i) : "scripts"; }
        if (inside) wants = take_key('S', 2);
        else {
            if (take_key('S', 2)) save(d, f, false);
            if (take_key('S', 3)) save(d, f, true);
            if (take_key('O', 2)) ask(d, f, "open");
            if (take_key('N', 2)) ask(d, f, "new");
        }
        if (take_key('B', 2)) mg_modal_open("designer blocks");
        run_time(d, f);
        if (d.mode == ANIMATE) time_keys(d, f);
        if (d.mode == ANIMATE && d.a.autokey) { // the arrows set keys as well
            std::vector<Start> was;
            for (auto& i : f.items) was.push_back({i.id, {i.x, i.y, i.w, i.h}});
            const size_t n = f.items.size();
            keys(d, f);
            if (n == f.items.size()) for (auto& b : was) if (FormItem* i = f.find(b.id)) {
                const float by[4] = {i->x - b.r.x, i->y - b.r.y, i->w - b.r.w, i->h - b.r.h};
                i->x = b.r.x; i->y = b.r.y; i->w = b.r.w; i->h = b.r.h;
                const Pose p = pose_of(d, f, *i); const float at[4] = {p.x, p.y, p.w, p.h};
                for (int k = 0; k < 4; k++) if (by[k] != 0) set_key(d, f, *i, k, at[k] + by[k]);
            }
        }
        else if (d.mode == 0 || d.mode == ANIMATE || (d.mode == 1 && !typing())) keys(d, f);
        mg_content_begin();
        if (d.many) { page_strip(d, f, alloc(0, 30)); }
        const Layout l = top();
        const float gap = 10, left = d.mode == 0 ? 186.f : 0.f, right = d.mode == 0 ? 292.f : 0.f, h = std::max(120.f, l.bottom - l.y);
        const Rect mid{l.x + (left > 0 ? left + gap : 0), l.y, std::max(100.f, l.w - left - right - (left > 0 ? 2 * gap : 0)), h};
        if (d.mode == 0) {
            const float tree = floorf(h * .3f);
            const int here = mg_collab_count(f.name.c_str());
            const float crowd = here > 0 ? std::min(h * .45f, 58 + 42.f * (float)here) : 0;
            toolbox(d, {l.x, l.y, left, h - (crowd > 0 ? crowd + gap : 0)});
            if (crowd > 0) {
                lay_push(Flow::V, {l.x, l.y + h - crowd, left, crowd}, M(MG_METRIC_GAP));
                mg_panel_begin("Together##people", "users", crowd);
                people(d, f);
                mg_panel_end();
                lay_pop();
            }
            canvas(d, f, {mid.x, mid.y, mid.w, mid.h - 32});
            bar(d, f, {mid.x, mid.b() - 27, mid.w, 27});
            clean(d, f);
            properties(d, f, {l.x + l.w - right, l.y, right, h - tree - gap});
            clean(d, f);
            lay_push(Flow::V, {l.x + l.w - right, l.y + h - tree, right, tree}, M(MG_METRIC_GAP));
            mg_panel_begin("All controls##outline", "layers", tree);
            outline(d, f, 0, 0);
            if (f.items.empty()) mg_text_muted("Nothing here yet.");
            mg_panel_end();
            lay_pop();
        } else if (d.mode == 1) {
            const float w = floorf(mid.w * .44f);
            write_code(d, f, {mid.x, mid.y, w, mid.h});
            canvas(d, f, {mid.x + w + gap, mid.y, mid.w - w - gap, mid.h});
            clean(d, f);
        } else if (d.mode == ANIMATE) {
            const float side = 200, wide = 292, line_ = clampf(floorf(h * .33f), 170, 320), up = h - line_ - gap, own = std::min(h * .5f, 316 + 28.f * (float)std::min<size_t>(f.clips.size(), 4));
            const Rect c{l.x + side + gap, l.y, std::max(100.f, l.w - side - wide - 2 * gap), up};
            clips_panel(d, f, {l.x, l.y, side, f.clips.empty() ? 96.f : own});
            const float used = (f.clips.empty() ? 96.f : own) + gap;
            moves_panel(d, f, {l.x, l.y + used, side, h - used});
            canvas(d, f, {c.x, c.y, c.w, c.h - 32});
            bar(d, f, {c.x, c.b() - 27, c.w, 27});
            clean(d, f);
            animate_panel(d, f, {l.x + l.w - wide, l.y, wide, up});
            timeline(d, f, {c.x, l.y + up + gap, l.w - side - gap, line_});
            clean(d, f);
        } else if (d.mode == 2) preview(d, f, mid);
        else code(d, f, mid);
        top().y = l.y + h + top().gap;
        mg_content_end();
        dialogs(d, f);
    }
    mg_window_end();
    if (flags & MG_WINDOW_FILL) everything(d, f, inside);
    g->plain = plain;
    f.w = clampf(f.w, 80, 10000); f.h = clampf(f.h, 60, 10000);
    clean(d, f);
    commit(d, f, false);
    d.me.mode = d.mode; d.me.picked.clear(); d.me.doing = doing(d, f);
    for (int id : d.sel) if (FormItem* i = f.find(id)) if (d.me.picked.size() < 100) d.me.picked.push_back(i->name);
    collab_presence(f.name, d.me);
    if (!inside && !d.out.empty() && (f.path.empty() || whole(d, f) != d.saved) && !save(d, f, false)) d.out.clear(); // the scripts read the file
    return inside ? wants : d.saved != before && !f.path.empty();
}
extern "C" const char* mg_designer_wish(const char* form) {
    static std::string s;
    s.clear();
    if (g && form && all().count(form)) s.swap(all()[form].out);
    return s.c_str();
}
