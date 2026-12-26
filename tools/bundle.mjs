// Joins the library and a script into one LocalScript: node tools/bundle.mjs examples/basic.luau out.luau
import fs from "node:fs";
const [, , input, output] = process.argv;
const names = ["Util", "Path", "Icons", "Themes", "Highlight", "Effects", "Group", "init"];
let out = "-- MeGUI test in one file. Paste it into a LocalScript in StarterPlayer > StarterPlayerScripts, then press Play.\n-- The library comes first. The part to edit is at the very bottom, after YOUR UI.\n\n";
for (const name of names) {
  const code = fs.readFileSync(`src/${name}.luau`, "utf8")
    .replace(/^--!\w+\n/, "")
    .replace(/^export type/gm, "type")
    .replace(/require\(script(?:\.Parent)?\.(\w+)\)/g, "$1Module");
  out += `local ${name === "init" ? "MeGUI" : name + "Module"} = (function()\n${code}end)()\n\n`;
}
out += "-- ==================== YOUR UI ====================\n\n" + fs.readFileSync(input, "utf8");
fs.writeFileSync(output, out);
