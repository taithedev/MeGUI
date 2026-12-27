// Builds web/megui.js and web/megui.wasm. Needs em++ of Emscripten on the PATH: https://emscripten.org
import { spawnSync } from "node:child_process";
import fs from "node:fs";
import { functions } from "../web/functions.js";

process.chdir(new URL("..", import.meta.url).pathname.replace(/^\/(\w:)/, "$1"));
const sources = fs.readdirSync("native/src").filter((f) => f.endsWith(".cpp") && f !== "app_glfw.cpp").map((f) => `native/src/${f}`);
const result = spawnSync("em++", [
  "-std=c++17", "-Os", "web/extra.cpp", ...sources, "-Inative/include", "-Inative/third_party", "--no-entry",
  "-sMODULARIZE", "-sEXPORT_ES6", "-sEXPORT_NAME=createMeGUI", "-sENVIRONMENT=web,worker", "-sMIN_WEBGL_VERSION=2", "-sMAX_WEBGL_VERSION=2", "-sALLOW_MEMORY_GROWTH",
  `-sEXPORTED_FUNCTIONS=${["malloc", "free", ...Object.keys(functions)].map((f) => "_" + f)}`,
  "-sEXPORTED_RUNTIME_METHODS=HEAP32,HEAPU32,HEAPF32,HEAPU8,stackSave,stackAlloc,stackRestore",
  "-o", "web/megui.js",
], { stdio: "inherit", shell: process.platform === "win32" });
if (result.error) console.error("em++ was not found. Install Emscripten and activate it first.");
process.exit(result.status ?? 1);
