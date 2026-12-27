// Copies the icons of the C++ version: node tools/icons.mjs <folder of the cpp branch>
import fs from "node:fs";
const core = process.argv[2];
const icons = new Map();
for (const file of ["draw.cpp", "icons.inc"])
  for (const [, name, path] of fs.readFileSync(`${core}/src/${file}`, "utf8").split('#include "icons.inc"')[0].matchAll(/\{"([a-z0-9-]+)",\s*"([Mm@][^"]+)"\}/g)) if (!icons.has(name)) icons.set(name, path);
const rows = [...icons].map(([name, path]) => `\t["${name}"] = "${path}",\n`).join("");
fs.writeFileSync("src/Icons.luau", `--!strict\n-- 24x24 SVG path data, drawn as strokes. The same icons as the other MeGUI versions, made by tools/icons.mjs.\n-- @file+plus is the icon file with a small plus on it.\nreturn {\n${rows}}\n`);
console.log(icons.size + " icons");
