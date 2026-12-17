// Copyright (c) 2026 Yuzhong Wen
// SPDX-License-Identifier: MIT
// Run after make web. Intercept all requests so this exercises only dist/web.
import {createRequire} from "node:module";
import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";

const require = createRequire(new URL("../build/web/test/package.json", import.meta.url));
const {chromium} = require("playwright-core");
const browser = await chromium.launch({
    channel: "chrome", headless: true,
    args: ["--enable-gpu", "--enable-unsafe-swiftshader",
        ...(process.platform === "darwin" ? ["--use-angle=metal"] : [])]
});
try {
    const page = await browser.newPage({viewport: {width: 960, height: 540}});
    await page.route("**/*", async route => {
        const {origin, pathname} = new URL(route.request().url());
        if (origin !== "https://test.invalid") return route.abort();
        if (pathname === "/") return route.fulfill({contentType: "text/html", body: "<canvas></canvas>"});
        if (!/^\/[a-z]+\.(js|bin)$/.test(pathname)) return route.abort();
        const body = await readFile(new URL("../dist/web" + pathname, import.meta.url));
        const contentType = pathname.endsWith(".js") ? "text/javascript" : "application/octet-stream";
        return route.fulfill({contentType, body});
    });
    for (const mode of ["hardware", "legacy-depth", "single-sample"]) {
        await page.goto("https://test.invalid/");
        const stats = await page.evaluate(async mode => {
            const canvas = document.querySelector("canvas");
            const gl = canvas.getContext("webgl2", {alpha:false, depth:false, antialias:false});
            const extension = gl.getExtension.bind(gl);
            if (mode !== "hardware") {
                gl.getExtension = name => name === "EXT_clip_control" ? null : extension(name);
            }
            if (mode === "single-sample") {
                gl.getInternalformatParameter = () => new Int32Array();
            }
            const {createRenderer} = await import("./renderer.js");
            const film = await createRenderer(canvas, () => {});
            film.resize(800);
            const snap = (t, continuous) => {
                film.draw(t, continuous);
                const pixels = new Uint8Array(canvas.width * canvas.height * 4);
                gl.readPixels(0,0,canvas.width,canvas.height,gl.RGBA,gl.UNSIGNED_BYTE,pixels);
                if (gl.getError()) throw Error("WebGL error at " + t);
                return pixels;
            };
            const first = snap(.9,false);
            for (const t of [.917,.934,58.82,60.37,84.55,88.17,106.68,116.1,148.1]) film.draw(t,true);
            const backwards = snap(.9,true);
            film.draw(.916,true);
            film.resize(960);
            film.resize(800);
            const resized = snap(.9,true);
            // Compare pixels rather than PNG bytes. MSAA rounding can differ
            // between identical draws on a tile-based GPU.
            let sum = 0, difference = 0;
            for(let i = 0; i < first.length; i += 4) {
                sum += first[i];
                difference += Math.abs(first[i] - backwards[i]) + Math.abs(first[i] - resized[i]);
            }
            return {mean: 4*sum/first.length, error: 2*difference/first.length, samples: film.samples};
        }, mode);
        console.log(mode, stats);
        assert.ok(stats.mean > 10 && stats.mean < 240);
        assert.ok(stats.error < .1);
        if (mode === "single-sample") assert.equal(stats.samples, 1);
    }
} finally {
    await browser.close();
}
