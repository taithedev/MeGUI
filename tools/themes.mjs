// Copies the themes of the C++ version: node tools/themes.mjs <folder of the cpp branch>
import fs from "node:fs";
const source = fs.readFileSync(`${process.argv[2]}/src/theme.cpp`, "utf8");
const names = [...source.match(/THEME_NAMES\[\] = \{([^}]*)\}/)[1].matchAll(/"([^"]+)"/g)].map((m) => m[1]);
const clear = (alpha) => Math.round((1 - alpha / 255) * 1000) / 1000;
const mix = (a, b, t) => [16, 8, 0].reduce((sum, s) => sum | Math.round(((a >> s) & 255) * (1 - t) + ((b >> s) & 255) * t) << s, 0);
const hex = (c) => `hex(0x${c.toString(16).toUpperCase().padStart(6, "0")})`;
const themes = {};
for (const [, index, body] of source.slice(source.indexOf("Theme theme_make")).matchAll(/case (\d+): set\(([\s\S]*?)break;/g)) {
  const end = body.indexOf(")"), rest = body.slice(end);
  const all = body.slice(0, end).split(",").map((v) => parseInt(v, 16));
  const [base, glow, window, sidebar, card, field, edge, text, dim, faint, accent, accent2, onAccent] = all.map((v) => v >>> 8);
  const alpha = all.map((v) => v & 255);
  const metric = (name) => { const m = rest.match(new RegExp(`MG_METRIC_${name}\\]( = t\\.m\\[\\w+\\])? = ([\\d.]+)f?`)); return m ? +m[2] : null; };
  const color = (name) => { const m = rest.match(new RegExp(`MG_COL_${name}\\] = hex\\((0x\\w{8})`)); return m ? parseInt(m[1], 16) >>> 8 : null; };
  const state = (rest.match(/state\(([^)]*)\)/)?.[1].split(",").map((v) => parseInt(v, 16) >>> 8)) ?? [color("DANGER"), color("SUCCESS"), color("WARNING")];
  const day = /day\(\)|0x1A2540/.test(rest), liquid = /liquid\(\)/.test(rest), square = /MG_METRIC_WINDOW_RADIUS, MG_METRIC_CARD_RADIUS, MG_METRIC_FIELD_RADIUS\}/.test(rest);
  const t = { base, glow, window, windowT: clear(alpha[2]), sidebar, sidebarT: clear(alpha[3]), card, cardT: clear(alpha[4]), field, fieldT: clear(alpha[5]), edge, edgeT: clear(alpha[6]), text, dim, faint, accent: color("ACCENT") ?? accent, accent2, onAccent };
  // Roblox can't blur what is behind a window, so glass gets more of its own color to stay readable.
  if (liquid) Object.assign(t, { window: mix(window, base, 0.45), windowT: 0.1, sidebar: mix(sidebar, base, 0.45), sidebarT: 0.4, dim: mix(dim, mix(window, base, 0.45), 1 - alpha[8] / 255), faint: mix(faint, mix(window, base, 0.45), 1 - alpha[9] / 255) });
  if (state[0] !== null) Object.assign(t, { danger: state[0], success: state[1], warning: state[2] });
  t.shine = metric("GLOW") ?? (liquid ? 0 : day ? 0.15 : 0.55);
  t.solid = /MG_METRIC_SOLID\] = 1/.test(rest);
  t.radius = square ? 0 : metric("WINDOW_RADIUS") ?? (liquid ? 26 : 14);
  t.shadow = day ? 0x1a2540 : 0;
  t.shadowT = day ? 0.72 : 0.4;
  themes[names[+index]] = t;
}
for (const name of names) if (!themes[name]) throw new Error(`theme ${name} was not found`);
const line = ([key, value]) => `\t\t${key} = ${typeof value === "boolean" || /T$|^(shine|radius)$/.test(key) ? value : hex(value)},\n`;
const label = (name) => (/^\w+$/.test(name) ? name : `["${name}"]`);
let out = `--!strict
-- The same themes as the other MeGUI versions, made by tools/themes.mjs. A name with T at the end is a transparency.
local function hex(rgb: number): Color3
	return Color3.fromRGB(bit32.rshift(rgb, 16), bit32.band(bit32.rshift(rgb, 8), 255), bit32.band(rgb, 255))
end

local shared = {
	danger = hex(0xF0565B),
	success = hex(0x3FCF8E),
	warning = hex(0xF2B24C),
}

local order = {${names.map((n) => ` "${n}"`)} }
local themes: { [string]: { [string]: any } } = {
${names.map((n) => `\t${label(n)} = {\n${Object.entries(themes[n]).map(line).join("")}\t},\n`).join("")}}
for _, theme in themes do
	for key, color in shared do
		theme[key] = theme[key] or color
	end
end

return { order = order, themes = themes }
`;
fs.writeFileSync("src/Themes.luau", out);
console.log(`${names.length} themes`);
