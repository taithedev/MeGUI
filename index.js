// MeGUI for Node.js.
import { dlopen } from "node:process";
import { existsSync } from "node:fs";
import { native } from "./api.js";
import { library, target } from "./library.js";

if (!existsSync(library)) throw new Error(`MeGUI has no native library for ${target}. Install CMake and a C++ compiler, then run "npm run build" in the megui folder.`);
const loaded = { exports: {} };
dlopen(loaded, library);
native.connect(loaded.exports, () => new Promise(setImmediate));

export * from "./api.js";
