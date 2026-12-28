// Writes the presets of the Creator as Roblox modules: node tools/presets.mjs <folder with the MeGUI core>
import fs from "node:fs";
const core = process.argv[2];
if (!core) throw Error("Usage: node tools/presets.mjs <folder with the MeGUI core>");
const source = fs.readFileSync(`${core}/src/presets.inc`, "utf8").replace(/\r\n/g, "\n");
const word = '"((?:[^"\\\\]|\\\\.)*)"';
const all = [...source.matchAll(new RegExp(`\\{${word}, ${word}, ${word}, ${word}, (true|false), R"megui\\(([\\s\\S]*?)\\)megui"\\}`, "g"))]
  .map(([, name, group, icon, hint, form, text]) => ({ name, group, icon, hint, form: form === "true", text }));
if (all.length !== (source.match(/R"megui\(/g) ?? []).length) throw Error("Some presets were not read");
const out = new URL("../packages/presets/", import.meta.url);
for (const file of fs.readdirSync(out)) if (file !== "init.luau") fs.rmSync(new URL(file, out));
const groups = [...new Set(all.map((p) => p.group))];
for (const group of groups) {
  const items = all.filter((p) => p.group === group).map((p) => {
    let level = "=";
    while (p.text.includes(`]${level}]`)) level += "=";
    return `\t{\n\t\tname = "${p.name}",\n\t\ticon = "${p.icon}",\n\t\thint = "${p.hint}",\n\t\tform = ${p.form},\n\t\ttext = [${level}[\n${p.text}]${level}],\n\t},\n`;
  });
  fs.writeFileSync(new URL(`${group}.luau`, out), `-- Made by tools/presets.mjs\nreturn {\n${items.join("")}}\n`);
}
fs.writeFileSync(new URL("groups.luau", out), `-- Made by tools/presets.mjs\nreturn { ${groups.map((g) => `"${g}"`).join(", ")} }\n`);
console.log(`${all.length} presets in ${groups.length} groups`);
