#include <megui.hpp>
#include <cstdio>
extern "C" int icons(void);
int main() {
    bool on = true; float v = .6f; int n = 0;
    if (!mg_app_open("Test", 460, 380, MG_APP_HIDDEN)) { printf("no window: %s\n", mg_error()); return 2; }
    while (n++ < 5 && mg_app_begin()) { megui::window("Hello", [&] { megui::content([&] { megui::card("Sound", "volume", on, [&] { megui::slider("Volume", v, 0, 1); }); }); }); mg_app_end(); }
    mg_app_close();
    printf("%s, %d icons\n", mg_version(), icons());
}
