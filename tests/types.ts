// Only checked by the TypeScript compiler: npx tsc --noEmit --strict --module nodenext tests/types.ts
import * as ui from "../index.js";

enum Page { Home, Settings }
let page: Page = Page.Home, on = true, volume = 0.5, near = 1, far = 2, tint: ui.Rgba = [1, 0, 0, 1], open = true;
await ui.open("T", 100, 100, { hidden: true }, () => {
  ui.window("T", () => ui.content(() => {
    page = ui.nav("Home", "home", page, Page.Settings);
    on = ui.cardToggle("Card", "", on, () => { volume = ui.slider("V", volume, 0, 1); });
    ui.card("No icon", () => {});
    [near, far] = ui.range("R", near, far, 0, 9);
    tint = ui.color("Tint", tint);
    open = ui.dockPanel("P", "", { side: "left", open }, () => {});
    ui.table("t", ["A"], (column) => { const c: number | undefined = column; void c; });
    // @ts-expect-error not a style
    ui.button("B", "loud");
    // @ts-expect-error needs a function
    ui.card("C", "icon");
  }));
});
