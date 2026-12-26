// Compiles the native library for this computer. Needs CMake and a C++ compiler.
import { execFileSync } from "node:child_process";
import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { library, target } from "../library.js";

if (process.argv.includes("--if-missing") && existsSync(library)) process.exit(0);
const root = fileURLToPath(new URL("..", import.meta.url));
const build = join(root, "build");
const cmake = (...args) => execFileSync(process.env.CMAKE ?? "cmake", args, { stdio: "inherit", cwd: root });
try {
  cmake("-S", ".", "-B", build, "-DCMAKE_BUILD_TYPE=Release");
  cmake("--build", build, "--config", "Release", "--parallel");
} catch (error) {
  console.error(`\nMeGUI could not compile its native library for ${target}. Install CMake 3.16 and a C++17 compiler, then run: npm run build\n`);
  throw error;
}
mkdirSync(dirname(library), { recursive: true });
copyFileSync([join(build, "megui.node"), join(build, "Release", "megui.node")].find(existsSync), library);
console.log(`Built ${library}`);
