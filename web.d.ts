// MeGUI in a web page: load it once, then use the same functions as in Node.js.
export * from "./index.js";
export interface LoadOptions {
  /** Where to draw. Without one, the UI fills the page. */
  canvas?: HTMLCanvasElement;
  /** Where megui.wasm is, if it is not beside web/megui.js. */
  url?: string | URL;
  /** The contents of megui.wasm, if you have them already. */
  wasm?: ArrayBuffer | Uint8Array;
}
/** Loads MeGUI. Await it before you call anything else. */
export function load(options?: LoadOptions): Promise<void>;
