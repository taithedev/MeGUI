// What only the module for web pages needs.
#include "megui.h"
extern "C" int mg_headless() { const int ok = mg_embed_init(nullptr); if (ok) mg_sound_external(1); return ok; } // tests stay silent
