// Where the native library for this computer lives.
import { fileURLToPath } from "node:url";

export const target = `${process.platform}-${process.arch}`;
export const library = process.env.MEGUI_LIBRARY ?? fileURLToPath(new URL(`./prebuilds/${target}/megui.node`, import.meta.url));
