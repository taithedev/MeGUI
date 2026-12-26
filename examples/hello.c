/* The smallest app in plain C. The same functions work from any language that can call C. */
#include <megui.h>

int main(void) {
    int enabled = 1;
    float volume = 0.6f;

    if (!mg_app_open("Hello MeGUI", 460, 380, MG_APP_BORDERLESS | MG_APP_TRANSPARENT)) return 1;
    while (mg_app_begin()) {
        if (mg_window_begin("Hello", 0, 0, MG_WINDOW_FILL)) {
            mg_content_begin();
            mg_card_toggle_begin("Sound", "volume", &enabled);
            mg_slider_float("Volume", &volume, 0, 1, "%.2f");
            mg_card_end();
            mg_content_end();
        }
        mg_window_end();
        mg_app_end();
    }
    mg_app_close();
    return 0;
}
