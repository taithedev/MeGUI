// MeGUI for web pages. The same functions as in Node.js, after load():
//
//   import * as ui from "./web.js";
//   await ui.load({ canvas: document.querySelector("canvas") });
//   ui.open("Hello", 520, 360, () => ui.window("Hello", () => ui.content(() => ui.text("Hello, web"))));
import { native as api } from "./api.js";
import create from "./web/megui.js";
import { functions } from "./web/functions.js";

export * from "./api.js";

const encoder = new TextEncoder(), decoder = new TextDecoder();
let loading;

/**
 * Loads MeGUI once. Without a canvas, the UI fills the page.
 * url: where megui.wasm is, if not beside web/megui.js. wasm: its contents, if you have them already.
 */
export function load({ canvas, url, wasm } = {}) {
  return (loading ??= create({
    canvas,
    ...(wasm && { wasmBinary: wasm }),
    ...(url && { locateFile: () => String(url) }),
  }).then(start, (error) => { loading = undefined; throw error; }));
}

function start(module) {
  const native = {};
  for (const [name, type] of Object.entries(functions)) native[name] = bridge(module, name, type);
  api.connect(native, () => new Promise(requestAnimationFrame));
}

// The first letter is the result, the others are the arguments: v nothing, i int, u unsigned, f float, s text, S list of texts,
// I U F B arrays of int, unsigned, float and bytes that come back changed, G C the same for float and bytes that do not.
function bridge(m, name, type) {
  const call = m["_" + name], result = type[0], args = type.slice(1);
  const heaps = { I: "HEAP32", U: "HEAPU32", F: "HEAPF32", G: "HEAPF32", B: "HEAPU8", C: "HEAPU8" };
  const kinds = { I: Int32Array, U: Uint32Array, F: Float32Array, G: Float32Array, B: Uint8Array, C: Uint8Array };
  const wrong = () => { throw new TypeError("MeGUI: an argument has the wrong type"); };
  return (...given) => {
    const stack = m.stackSave(), large = [], back = [];
    const room = (bytes) => { // the stack is small
      if (bytes < 8192) return m.stackAlloc(bytes);
      const p = m._malloc(bytes);
      if (!p) throw new RangeError("MeGUI: out of memory");
      large.push(p);
      return p;
    };
    const text = (value) => {
      const data = encoder.encode(String(value)), p = room(data.length + 1);
      m.HEAPU8.set(data, p);
      m.HEAPU8[p + data.length] = 0;
      return p;
    };
    try {
      const values = [];
      for (let i = 0; i < args.length; i++) {
        const v = given[i], t = args[i];
        if (t === "i" || t === "u" || t === "f") values.push(typeof v === "symbol" || typeof v === "bigint" ? wrong() : Number(v));
        else if (t === "s") values.push(typeof v === "symbol" ? wrong() : text(v));
        else if (t === "S") {
          if (!Array.isArray(v)) wrong();
          const list = v.map(text), p = room(4 * list.length + 4);
          m.HEAPU32.set(list, p >> 2);
          values.push(p);
        } else if (v === undefined || v === null) values.push(0);
        else {
          if (!(v instanceof kinds[t])) wrong();
          const p = room(v.byteLength + 4), at = v.BYTES_PER_ELEMENT === 4 ? p >> 2 : p;
          m[heaps[t]].set(v, at);
          if (t !== "G" && t !== "C") back.push([v, heaps[t], at]);
          values.push(p);
        }
      }
      const r = call(...values);
      for (const [v, heap, at] of back) v.set(m[heap].subarray(at, at + v.length)); // read again: the memory may have grown
      if (result === "v") return undefined;
      if (result === "u") return r >>> 0;
      if (result !== "s") return r;
      let end = r;
      while (m.HEAPU8[end]) end++;
      return r ? decoder.decode(m.HEAPU8.subarray(r, end)) : "";
    } finally {
      for (const p of large) m._free(p);
      m.stackRestore(stack);
    }
  };
}
