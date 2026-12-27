// Builds the tests for older .NET and runs them on every version that is installed: node tests/old.mjs
import { execFile, execFileSync } from "node:child_process";
import { copyFileSync, existsSync, readdirSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
const here = fileURLToPath(new URL(".", import.meta.url)), windows = process.platform === "win32", out = here + "bin/Release/netstandard2.1/";
const run = (name, file, args = []) => new Promise((done) => execFile(file, args, { cwd: out, env: { ...process.env, LD_LIBRARY_PATH: out } }, (error, stdout, stderr) => {
  console.log(`${name}: ${(stdout + stderr).trim().split("\n").slice(-8).join("\n")}`);
  if (error) process.exitCode = 1;
  done();
}));
const runs = [];
for (const f of windows ? ["netstandard2.1", "net472"] : ["netstandard2.1"]) execFileSync("dotnet", ["build", here, "-c", "Release", "-f", f, "-nologo", "-v", "q"], { stdio: "inherit" });
if (windows) runs.push([".NET Framework", here + "bin/Release/net472/Tests.exe"]);
else { // a package does this through its runtimes folder
  const os = process.platform === "darwin" ? "osx" : "linux", file = os === "osx" ? "libmegui_native.dylib" : "libmegui_native.so", dir = out + "runtimes/";
  for (const d of readdirSync(dir)) if ([os, `${os}-${process.arch}`].includes(d) && existsSync(`${dir}${d}/native/${file}`)) copyFileSync(`${dir}${d}/native/${file}`, out + file);
}
const versions = execFileSync("dotnet", ["--list-runtimes"], { encoding: "utf8" }).split("\n").map((l) => l.match(/^Microsoft\.NETCore\.App (\S+)/)?.[1]).filter(Boolean);
if (!versions.length) throw new Error("no .NET found");
for (const v of versions) {
  const config = `${out}${v}.runtimeconfig.json`;
  writeFileSync(config, JSON.stringify({ runtimeOptions: { framework: { name: "Microsoft.NETCore.App", version: v }, rollForward: "Disable" } }));
  runs.push([".NET " + v, "dotnet", ["exec", "--runtimeconfig", config, out + "Tests.dll"]]);
}
while (runs.length) await Promise.all(runs.splice(0, 4).map((r) => run(...r))); // four at a time
