// The MeGUI designer: draw a user interface, save it, and load it from any language.
//   megui_designer [form.megui]
#include <megui.hpp>
namespace ui = megui;

int main(int argc, char** argv) {
    if (argc > 1 && !mg_form_load("form", argv[1])) std::fprintf(stderr, "%s\n", mg_error());
    return ui::run("MeGUI Designer", 1280, 820, [] { mg_designer("form", MG_WINDOW_FILL); });
}
