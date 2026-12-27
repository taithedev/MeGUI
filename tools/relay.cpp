// The meeting point for people who work together over the internet when no router lets the others in. Start it on a server everybody can reach:
//   megui_relay            port 47100
//   megui_relay 443        another port
//   megui_relay 443 local  only for programs on the same computer, to try it out
// In the designer the host types the name of that server. The relay stores nothing and cannot read what goes through it.
#include "../src/relay.h"
#include <cstdio>
#include <cstdlib>

int main(int count, char** words) {
    const int port = count > 1 ? atoi(words[1]) : mg::RELAY_PORT;
    mg::Relay r;
    if (port < 1 || port > 65535 || !r.open(port, count > 2 && !strcmp(words[2], "local"))) { fprintf(stderr, "Port %s cannot be used\n", count > 1 ? words[1] : "47100"); return 1; }
    printf("The relay listens on port %d. Ctrl+C ends it.\n", port);
    fflush(stdout);
    for (;;) r.step(1000);
}
