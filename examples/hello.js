// Run it: node examples/hello.js
import * as ui from "../index.js"; // in your own project: from "megui"

let enabled = true, volume = 0.6;

await ui.open("Hello MeGUI", 460, 380, () => {
  ui.window("Hello", () => ui.content(() => {
    enabled = ui.cardToggle("Sound", "volume", enabled, () => {
      volume = ui.slider("Volume", volume, 0, 1);
    });
    if (ui.button("Say hello", "accent")) {
      ui.notify("success", "Hello!", "It works.");
      ui.burst("confetti");
    }
  }));
});
