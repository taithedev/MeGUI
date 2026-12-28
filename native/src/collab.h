// Several people in one form: what changed, how changes of others fit in, and who does what. collab.cpp has the network, designer.cpp shows it.
#pragma once
#include "form.h"

namespace mg {

// One change. Names of controls identify them, so everybody can keep numbers of their own.
struct Op {
    enum Kind { Set = 0, Add, Remove, Rename, Order, Head, Count };
    int kind = Set;
    std::string name;       // the control. Order: all names in drawing order, one per line
    std::string key, value; // Set and Head: a property, "" = back to normal. Add: key = the kind, value = the properties. Rename: value = the new name
    bool operator==(const Op& o) const { return kind == o.kind && name == o.name && key == o.key && value == o.value; }
};
using Ops = std::vector<Op>;
using Names = std::map<std::string, std::string>; // old name, new name

// A form as plain properties. Only what differs from a new control is in there; "in" is the box around it.
struct DocNode { std::string kind; std::map<std::string, std::string> props; bool operator==(const DocNode& o) const { return kind == o.kind && props == o.props; } };
struct Doc {
    std::map<std::string, std::string> head;
    std::map<std::string, DocNode> nodes;
    std::vector<std::string> order;
    bool operator==(const Doc& o) const { return head == o.head && nodes == o.nodes && order == o.order; }
};
Doc doc_of(const Form& f);
bool doc_read(Doc& d, const std::string& text); // the text of a form
std::string doc_text(const Doc& d);
Ops doc_diff(const Doc& a, const Doc& b, const Names& renamed = {}); // what turns a into b
void doc_apply(Doc& d, const Ops& ops);
// The same for changes somebody made before they knew all of d: new controls whose name is taken get another one. ops becomes what really happened.
void doc_merge(Doc& d, Ops& ops, Names& moved);
void ops_rename(Ops& ops, const Names& names);
void form_adopt(Form& f, const Doc& d, const Names& moved = {}); // f shows d from now on. Controls that stay keep their id, also under a new name

struct Presence {
    bool pointer = false; float x = 0, y = 0; // on the form
    int mode = 0;                             // the tab of the designer
    std::vector<std::string> picked;
    std::string doing;
};
struct Member { int id = 0; std::string name; Presence at; float x = 0, y = 0; bool placed = false; };
const int COLLAB_MOST = 5, COLLAB_FREE = 4; // five when the host has MeGUI Pro
Col member_color(int id);

struct Change { int author; Ops ops; };
struct CollabNews { bool fresh = false; std::vector<Change> changes; struct Line { int id; std::string text; }; std::vector<Line> lines; }; // fresh: another form arrived
CollabNews collab_news(const std::string& form);                  // since the last call
void collab_presence(const std::string& form, const Presence& p); // what you do
int collab_state(const std::string& form);
int collab_me(const std::string& form);
int collab_most(const std::string& form);                         // members at the same time
std::vector<Member>& collab_members(const std::string& form);     // you too, sorted by id
void collab_frame();                                              // once a frame, for all of them
void collab_close();
extern bool collab_local; // tests: never listen to the network
extern std::string collab_router; // where routers are looked for. Tests have one of their own

} // namespace mg
