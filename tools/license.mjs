// Licenses of MeGUI Pro. Only the owner of MeGUI needs this.
//   node tools/license.mjs keygen <private.pem>                    makes the pair of keys. Keep the file secret and keep a copy of it
//   node tools/license.mjs make <private.pem> [last day, 2027-12-31]  prints a license. Without a day it never ends
//                                                                  Pro is monthly: give the last day of the month that was paid, and a new license each month
//   node tools/license.mjs check <64 digits of src/pro.h> <license>
import { createPrivateKey, createPublicKey, generateKeyPairSync, randomBytes, sign, verify } from "node:crypto";
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { pathToFileURL } from "node:url";

const b64 = (b) => Buffer.from(b).toString("base64url");
export const publicHex = (key) => createPublicKey(key).export({ format: "der", type: "spki" }).subarray(-32).toString("hex");
/** until: "2027-12-31", or nothing for a license that never ends */
export function makeLicense(privateKey, until = "", id = randomBytes(8).toString("hex")) {
    if (until && !/^\d{4}-\d\d-\d\d$/.test(until)) throw new Error("The last day looks like 2027-12-31");
    if (!/^[\w-]{1,64}$/.test(id)) throw new Error("The number of a license has letters, digits and - only");
    const text = `pro ${id} ${until ? until.replaceAll("-", "") : 0}`;
    return `MEGUI-${b64(text)}.${b64(sign(null, Buffer.from(text), privateKey))}`;
}
export function readLicense(hex, license) {
    const m = /^MEGUI-([\w-]+)\.([\w-]+)$/.exec(license.replace(/\s/g, ""));
    if (!m) return null;
    const key = createPublicKey({ key: Buffer.concat([Buffer.from("302a300506032b6570032100", "hex"), Buffer.from(hex, "hex")]), format: "der", type: "spki" });
    const text = Buffer.from(m[1], "base64url");
    if (!verify(null, text, key, Buffer.from(m[2], "base64url"))) return null;
    const [plan, id, until] = text.toString().split(" ");
    return { plan, id, until: until === "0" ? "" : until.replace(/(\d{4})(\d\d)(\d\d)/, "$1-$2-$3") };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const [what, file, more] = process.argv.slice(2);
    if (what === "keygen" && file) {
        if (existsSync(file)) { console.error(`${file} is there already. Whoever loses it cannot make licenses for the copies that are out`); process.exit(1); }
        const { privateKey } = generateKeyPairSync("ed25519");
        writeFileSync(file, privateKey.export({ format: "pem", type: "pkcs8" }), { mode: 0o600 });
        console.log(`The private half is in ${file}. Never put it into a repository.\nThis goes into src/pro.h as MG_PRO_PUBLIC_KEY:\n${publicHex(privateKey)}`);
    } else if (what === "make" && file) console.log(makeLicense(createPrivateKey(readFileSync(file)), more));
    else if (what === "check" && file && more) { const l = readLicense(file, more); console.log(l ?? "Not right"); process.exit(l ? 0 : 1); }
    else { console.error("node tools/license.mjs keygen <file> | make <file> [last day] | check <public key> <license>"); process.exit(1); }
}
