// Makes MeGUI-<version>.unitypackage, for people who want the files in Assets instead of a package:
//   node tools~/unitypackage.mjs <output folder> [folder of the package, usual is this repository]
// It is a .tar.gz with a folder for each file, named by its guid: asset, asset.meta and pathname.
import fs from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";
import { gzipSync } from "node:zlib";

const [out = ".", from = "."] = process.argv.slice(2), root = "Assets/MeGUI";
const version = JSON.parse(fs.readFileSync(path.join(from, "package.json"), "utf8")).version;
// Folders with ~ are hidden from Unity, so they get another name here.
const parts = [["Runtime"], ["Editor"], ["Plugins"], ["Prefabs"], ["Themes"], ["Samples~", "Samples"], ["Creator~", "Creator"], ["Documentation~", "Documentation"], ["README.md"], ["LICENSE.md"]];
const entries = new Map(), guids = new Map();

const guidOf = (meta) => meta.match(/^guid: ([0-9a-f]{32})\s*$/m)?.[1];
function add(source, target) {
  const folder = fs.statSync(source).isDirectory();
  const made = createHash("md5").update("com.taithedev.megui/" + target).digest("hex"); // always the same, so that a newer version replaces the file
  let meta = fs.existsSync(source + ".meta") ? fs.readFileSync(source + ".meta", "utf8") : `fileFormatVersion: 2\nguid: ${made}\n${folder ? "folderAsset: yes\n" : ""}${/\.cs$/.test(source) ? "MonoImporter" : "DefaultImporter"}:\n  externalObjects: {}\n  userData: \n  assetBundleName: \n  assetBundleVariant: \n`;
  if (/\.megui$/.test(source) && !fs.existsSync(source + ".meta")) meta = `fileFormatVersion: 2\nguid: ${made}\n`; // Unity finds the importer itself
  const guid = guidOf(meta);
  if (!guid) throw new Error("no guid in " + source + ".meta");
  if (guids.has(guid)) throw new Error(`${source} has the same guid as ${guids.get(guid)}`);
  guids.set(guid, source);
  entries.set(target, { guid, meta, data: folder ? null : fs.readFileSync(source) });
  if (folder) for (const name of fs.readdirSync(source).sort()) if (!name.startsWith(".") && !name.endsWith(".meta")) add(path.join(source, name), target + "/" + name);
}
entries.set(root, { guid: createHash("md5").update(root).digest("hex"), data: null, meta: null });
for (const [name, as = name] of parts) if (fs.existsSync(path.join(from, name))) add(path.join(from, name), root + "/" + as);
entries.get(root).meta = `fileFormatVersion: 2\nguid: ${entries.get(root).guid}\nfolderAsset: yes\nDefaultImporter:\n  externalObjects: {}\n  userData: \n  assetBundleName: \n  assetBundleVariant: \n`;

const blocks = [];
function file(name, data) {
  data = Buffer.from(data);
  const h = Buffer.alloc(512);
  h.write(name, 0, 100); h.write("0000644\0", 100); h.write("0000000\0", 108); h.write("0000000\0", 116); h.write(data.length.toString(8).padStart(11, "0") + "\0", 124); h.write("00000000000\0", 136);
  h.write("        ", 148); h.write("0", 156); h.write("ustar\0" + "00", 257);
  h.write(h.reduce((a, b) => a + b, 0).toString(8).padStart(6, "0") + "\0 ", 148);
  blocks.push(h, data, Buffer.alloc((512 - (data.length % 512)) % 512));
}
for (const [target, { guid, meta, data }] of entries) { if (data) file(guid + "/asset", data); file(guid + "/asset.meta", meta); file(guid + "/pathname", target); }
blocks.push(Buffer.alloc(1024));
fs.mkdirSync(out, { recursive: true });
const to = path.join(out, `MeGUI-${version}.unitypackage`);
fs.writeFileSync(to, gzipSync(Buffer.concat(blocks), { level: 9 }));
console.log(`${to}: ${entries.size} files and folders, ${(fs.statSync(to).size / 1048576).toFixed(1)} MB`);
