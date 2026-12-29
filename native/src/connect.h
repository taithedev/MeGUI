// Programs with an AI on this computer, and an AI of your own with a key. connect.cpp and assist.cpp
#pragma once
#include "form.h"

namespace mg {

struct AiProgram {
    std::string id, title, icon, file, group, then; // file: its settings. group: where servers are in there, "" = TOML. then: what to do afterwards
    bool here = false, connected = false, gone = false; // gone: it is connected with a megui_mcp that is not there any more
    std::string command;
};
std::vector<AiProgram> ai_programs();
bool ai_connect(const std::string& id, const std::string& exe, const std::string& folder, std::string& err);
bool ai_disconnect(const std::string& id, std::string& err);
std::string ai_folder(const std::string& form);

std::string form_guide(); // how forms are written, for an AI

// An AI of your own: a key, and who it is for. The key stays on this computer; it goes to that address only.
struct Assist {
    enum { CLAUDE = 0, OTHER = 1 };
    int who = CLAUDE;
    std::string key, model, address; // address: of OTHER, everything before /chat/completions
    bool keep = false;               // remember the key
};
Assist& assist();                    // what was kept the last time
bool assist_keep();                  // writes it, with the key only when it should be kept
std::string assist_request(const Assist& a, const std::string& form, const std::string& wish); // the question as JSON
std::string assist_answer(int who, const std::string& body, std::string& form); // "" = form is a form now, otherwise what is wrong
bool assist_ask(const std::string& form, const std::string& wish); // one at a time
bool assist_busy();
bool assist_done(std::string& before, std::string& form, std::string& err); // true once, when an answer is there
void assist_forget();                // the answer is not wanted any more

} // namespace mg
