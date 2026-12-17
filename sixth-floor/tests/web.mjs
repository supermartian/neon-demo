// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
// Verify the actual browser payload without importing Apple frameworks or a DOM.
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {gunzipSync} from "node:zlib";
import {createHash} from "node:crypto";

const load = name => readFileSync(new URL("../dist/web/" + name, import.meta.url));
for (const [page, assets] of [
    ["index.html", ["player.js", "poster.webp"]],
    ["player.js", ["renderer.js", "timing.js", "Song.m4a"]],
    ["renderer.js", ["film.bin", "textures.bin"]]
]) {
    const source = load(page).toString();
    for (const asset of assets) {
        const hash = createHash("sha256").update(load(asset)).digest("hex").slice(0,16);
        assert.ok(source.includes(asset + "?v=" + hash), page + " references stale " + asset);
    }
}
const file = gunzipSync(load("film.bin"));
const end = 4 + file.readUInt32LE(0);
const index = JSON.parse(file.subarray(4, end));
const span = ([offset, size]) => file.subarray(end + offset, end + offset + size);
const textures = load("textures.bin");
for (const [key, [at, n]] of Object.entries(index.maps)) {
    assert.ok(at + n <= textures.length, key);
    assert.equal(textures.toString("ascii", at + 8, at + 12), "WEBP", key);
}
const badFile = () => 8;
const wasi = {fd_write: badFile, fd_close: badFile, fd_seek: badFile};
const {instance} = await WebAssembly.instantiate(span(index.wasm), {wasi_snapshot_preview1: wasi});
const wasm = instance.exports;
wasm._initialize();
const address = wasm.init();
const table = () => new Uint32Array(wasm.memory.buffer, address, 48);
new Uint8Array(wasm.memory.buffer, table()[0], 120000).set(span(index.curves));
new Uint8Array(wasm.memory.buffer, table()[1], index.cat[1]).set(span(index.cat));

function frame(sample) {
    wasm.draw(sample, 0, 0);
    const a = table();
    const lens = new Float32Array(wasm.memory.buffer, a[2], 104);
    assert.ok(lens.every(Number.isFinite) && lens[3] > 0, 'Invalid lens at ' + sample);
    const digest = createHash('sha256').update(lens);
    let count = 0;
    for (let j = 0; j < 5; ++j) {
        const [regular, ptr, total] = a.subarray(16 + 3*j, 19 + 3*j);
        assert.ok(regular <= total);
        const batch = new Uint8Array(wasm.memory.buffer, ptr, total * (j === 4 ? 48 : 80));
        count += regular;
        digest.update(batch);
    }
    digest.update(new Uint8Array(wasm.memory.buffer, a[31], a[32]*48));
    assert.ok(count > 0, 'Empty frame at ' + sample);
    return digest.digest('hex');
}
const cues = [0, 43200, 1149700, 1204800, 2148000, 2831882, 2831883, 2920167, 2920168,
    3500000, 3859200, 4067951, 4067952, 4202400, 4274400, 5119200, 5482080, 5890560,
    6180000, 6864000, 7103520, 7199999];
const expected = cues.map(frame);
for (let j = cues.length - 1; j >= 0; j--) {
    assert.equal(frame(cues[j]), expected[j], "Seek changed geometry at " + cues[j]);
}
console.log(cues.length + " deterministic frames, " + Object.keys(index.maps).length + " textures");

// Run the shipped timing module as an ES module even in older Node projects.
const {FrameClock, Quality} = await import("data:text/javascript;base64," + load("timing.js").toString("base64"));
const clock = new FrameClock();
const quantize = t => Math.floor(t * 48000 / 128) * 128 / 48000;
let prev = clock.sample(0, 0);
let raw = 0, smooth = 0;
for (let j = 1; j <= 600; j++) {
    const t = j / 60;
    const next = clock.sample(j * 1000 / 60, quantize(t));
    assert.ok(clock.continuous && next > prev && Math.abs(next - t) < .003);
    raw += (quantize(t) - quantize(t - 1/60) - 1/60)**2;
    smooth += (next - prev - 1/60)**2;
    prev = next;
}
assert.ok(smooth < raw / 100);
assert.equal(clock.sample(10016, 65.7), 65.7);
assert.equal(clock.continuous, false);
clock.reset();
assert.equal(clock.sample(10032, 65.707), 65.707);
assert.equal(clock.continuous, false);
assert.equal(clock.sample(11000, 66.675), 66.675);
assert.equal(clock.continuous, false);
const quality = new Quality();
let width = 1600;
for (let j = 0; j < 70; j++) width = quality.update(j * 35, width, 1920);
assert.equal(width, 1280);
for (let j = 0; j < 130; j++) width = quality.update(2450 + j * 16, width, 1920);
assert.equal(width, 1280);
console.log("Clock RMS step error with 128-sample audio blocks, ms",
    ...[raw,smooth].map(n => (Math.sqrt(n / 600) * 1000).toFixed(3)));
