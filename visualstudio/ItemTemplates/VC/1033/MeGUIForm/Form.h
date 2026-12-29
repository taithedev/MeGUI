// What $class$ does. How it looks is in $file$: double-click that file to draw it.
// To show it:  #include "$class$.h"  and  int main() { return $class$().run(); }
#pragma once
#include <megui.hpp>
#include <cstdio>

struct $class$ {
    megui::Form form{"$class$"};

    // Shows the form until it is closed.
    int run() {
        if (!form.load(R"($path$)")) { std::fprintf(stderr, "%s\n", mg_error()); return 1; }
        return form.run([this] { frame(); });
    }

    void frame() {
$calls$        // [MeGUI calls] The designer adds a line above this one for each control that has a function.
    }

$functions$    // [MeGUI functions] The designer adds new functions above this line. Everything here is yours to change.
};
