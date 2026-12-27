// Makes the package with the native libraries of every platform:
//   node tools~/pack.mjs <folder with native-win-x64 and so on> <output folder> [folder with designer-win-x64 and so on]
// Without arguments it only writes the import settings of the library in this repository.
import fs from "node:fs";
import path from "node:path";

const plugins = {
  "win-x64": { file: "Plugins/Windows/x86_64/megui_native.dll", guid: "52e645eaf153fad4f80f0311312a1784", target: "Win64", cpu: "x86_64", editor: "Windows" },
  "win-x86": { file: "Plugins/Windows/x86/megui_native.dll", guid: "52e645eaf153fad4f80f0311312a1785", target: "Win", cpu: "x86" },
  "linux-x64": { file: "Plugins/Linux/x86_64/libmegui_native.so", guid: "52e645eaf153fad4f80f0311312a1786", target: "Linux64", cpu: "x86_64", editor: "Linux" },
  osx: { file: "Plugins/macOS/libmegui_native.dylib", guid: "52e645eaf153fad4f80f0311312a1787", target: "OSXUniversal", cpu: "AnyCPU", editor: "OSX" },
};
const targets = ["Linux64", "OSXUniversal", "Win", "Win64"];

function meta(p) {
  let data = `  - first:
      : Any
    second:
      enabled: 0
      settings:
        Exclude Editor: ${p.editor ? 0 : 1}
${targets.map((t) => `        Exclude ${t}: ${t === p.target ? 0 : 1}\n`).join("")}  - first:
      Any: 
    second:
      enabled: 0
      settings: {}
  - first:
      Editor: Editor
    second:
      enabled: ${p.editor ? 1 : 0}
      settings:
        CPU: ${p.editor === "OSX" ? "AnyCPU" : p.cpu}
        DefaultValueInitialized: true
        OS: ${p.editor || "AnyOS"}
`;
  for (const t of targets)
    data += `  - first:
      Standalone: ${t}
    second:
      enabled: ${t === p.target ? 1 : 0}
      settings:
        CPU: ${t === p.target ? p.cpu : "None"}
`;
  return `fileFormatVersion: 2
guid: ${p.guid}
PluginImporter:
  externalObjects: {}
  serializedVersion: 2
  iconMap: {}
  executionOrder: {}
  defineConstraints: []
  isPreloaded: 0
  isOverridable: 0
  isExplicitlyReferenced: 0
  validateReferences: 1
  platformData:
${data}  userData: 
  assetBundleName: 
  assetBundleVariant: 
`;
}
function folder(dir, id) {
  const guid = [...dir].reduce((h, c) => (h * 31n + BigInt(c.charCodeAt(0))) & 0xffffffffffffffffn, BigInt(id)).toString(16).padStart(32, "7");
  fs.writeFileSync(dir + ".meta", `fileFormatVersion: 2\nguid: ${guid}\nfolderAsset: yes\nDefaultImporter:\n  externalObjects: {}\n  userData: \n  assetBundleName: \n  assetBundleVariant: \n`);
}

const [, , native, out, designer] = process.argv;
if (!native) fs.writeFileSync(plugins["win-x64"].file + ".meta", meta(plugins["win-x64"]));
else {
  fs.mkdirSync(out, { recursive: true });
  const skip = new Set([native, out, designer].filter(Boolean).map((p) => path.relative(".", p).split(path.sep)[0])); // both may be in this folder
  for (const name of fs.readdirSync(".")) if (!/^\.|^(docs|tools)~$/.test(name) && !skip.has(name)) fs.cpSync(name, path.join(out, name), { recursive: true });
  const home = process.cwd();
  native && process.chdir(out);
  for (const [rid, p] of Object.entries(plugins)) {
    const from = path.join(path.resolve(home, native), "native-" + rid, path.basename(p.file));
    if (!fs.existsSync(from)) throw new Error("missing " + from);
    fs.mkdirSync(path.dirname(p.file), { recursive: true });
    fs.copyFileSync(from, p.file);
    fs.writeFileSync(p.file + ".meta", meta(p));
    for (let dir = path.posix.dirname(p.file); dir !== "."; dir = path.posix.dirname(dir)) if (!fs.existsSync(dir + ".meta")) folder(dir, 7);
  }
  if (designer) for (const [rid, file] of [["win-x64", "megui_designer.exe"], ["linux-x64", "megui_designer"], ["osx", "megui_designer"]]) {
    fs.mkdirSync("Designer~/" + rid, { recursive: true });
    fs.copyFileSync(path.join(path.resolve(home, designer), "designer-" + rid, file), `Designer~/${rid}/${file}`);
    fs.chmodSync(`Designer~/${rid}/${file}`, 0o755);
    const ai = file.replace("designer", "mcp"), made = path.join(path.resolve(home, designer), "designer-" + rid, ai); // the server for AIs
    if (fs.existsSync(made)) { fs.copyFileSync(made, `Designer~/${rid}/${ai}`); fs.chmodSync(`Designer~/${rid}/${ai}`, 0o755); }
  }
  console.log("packed " + Object.keys(plugins).length + " platforms");
}
