import assert from "node:assert/strict";
import { createServer } from "node:http";
import { createRequire } from "node:module";
import { mkdtemp, readFile, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { build } from "esbuild";
import { chromium } from "playwright";
import { PNG } from "pngjs";
import * as reactExports from "../dist/index.js";
import * as vueExports from "../vue/dist/index.js";
import { installClock } from "./clock.mjs";

const noWebGL = process.argv.includes("--no-webgl");
const parity = dirname(fileURLToPath(import.meta.url));
const root = dirname(parity);
const artifacts = await mkdtemp(join(tmpdir(), "liquidui-parity-"));
const vueRequire = createRequire(join(root, "vue/package.json"));

assert.deepEqual(Object.keys(vueExports), Object.keys(reactExports), "The built packages export the same controls");
const reactStyles = await readFile(join(root, "dist/styles.css"));
const vueStyles = await readFile(join(root, "vue/dist/styles.css"));
assert(reactStyles.equals(vueStyles), "The CSS exports are byte-identical");

async function bundle(name) {
  const result = await build({
    entryPoints: [join(parity, name + ".mjs")], platform: "browser", format: "esm", bundle: true,
    write: false, minify: true, define: { "process.env.NODE_ENV": '"production"', __VUE_OPTIONS_API__: "true", __VUE_PROD_DEVTOOLS__: "false", __VUE_PROD_HYDRATION_MISMATCH_DETAILS__: "false" },
    alias: { vue: dirname(vueRequire.resolve("vue/package.json")) },
  });
  return result.outputFiles[0].contents;
}

const [react, vue, html, css, wallpaper, font] = await Promise.all([
  bundle("react"), bundle("vue"), readFile(join(parity, "index.html")), readFile(join(root, "site/src/site.css")),
  readFile(join(root, "site/src/backdrops/sonoma.webp")),
  readFile(join(root, "vue/node_modules/@fontsource-variable/geist/files/geist-latin-wght-normal.woff2")),
]);
const assets = new Map([
  ["/react", ["text/html", html]], ["/vue", ["text/html", html]],
  ["/react.js", ["text/javascript", react]], ["/vue.js", ["text/javascript", vue]],
  ["/site.css", ["text/css", css]], ["/sonoma.webp", ["image/webp", wallpaper]], ["/geist.woff2", ["font/woff2", font]],
]);
const server = createServer((req, res) => {
  const asset = assets.get(new URL(req.url, "http://localhost").pathname);
  if (!asset) return res.writeHead(404).end();
  res.writeHead(200, { "Content-Type": asset[0] }).end(asset[1]);
});
await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
const url = "http://127.0.0.1:" + server.address().port;

async function interact(name, browser) {
  const page = await browser.newPage({ viewport: { width: 840, height: 720 }, reducedMotion: "reduce" });
  page.setDefaultTimeout(10_000);
  const errors = [];
  page.on("pageerror", error => errors.push(error.message));
  try {
    await page.goto(url + "/" + name + "?interactions");
    const form = page.locator("#fields");
    const values = () => form.evaluate(el => Object.fromEntries(new FormData(el)));
    const initial = await values();
    await form.getByRole("textbox", { name: "Text" }).fill("Edited");
    await form.getByRole("searchbox").fill("Other");
    await form.getByRole("checkbox").uncheck();
    await form.getByRole("slider").press("End");
    await form.getByRole("combobox", { name: "Select", exact: true }).selectOption("one");
    await form.getByRole("radio", { name: "Two" }).check();
    await form.getByRole("button", { name: "Increase" }).click();
    await form.getByRole("combobox", { name: "Combobox", exact: true }).fill("Two");
    await page.getByRole("listbox", { name: "Combobox" }).getByRole("option", { name: "Two" }).click();
    const edited = await values();
    await form.getByRole("button", { name: "Reset", exact: true }).click();
    await page.evaluate(() => new Promise(resolve => setTimeout(resolve, 0)));
    const reset = await values();

    const controlled = page.locator("#controlled-fields");
    await controlled.getByRole("textbox").fill("Rejected");
    await controlled.getByRole("checkbox").click();
    await controlled.getByRole("slider").press("End");
    await controlled.getByRole("combobox", { name: "Controlled select" }).selectOption("one");
    await controlled.getByRole("radio", { name: "One" }).click();
    await controlled.getByRole("button", { name: "Reset controlled fields" }).click();
    await page.evaluate(() => new Promise(resolve => setTimeout(resolve, 0)));
    const retained = await controlled.evaluate(el => Object.fromEntries(new FormData(el)));

    const toggle = page.getByRole("switch");
    await toggle.hover();
    await page.mouse.down();
    await toggle.dispatchEvent("pointercancel");
    await toggle.press("Space");
    const afterCancel = await toggle.getAttribute("aria-checked");
    await page.mouse.move(0, 0);
    await page.mouse.up();

    const item = page.getByRole("button", { name: "Item", exact: true });
    await item.focus();
    // Some browsers leave the shortcut to the page without a contextmenu event.
    await item.dispatchEvent("keydown", { key: "F10", shiftKey: true });
    const keyboardMenu = await page.getByRole("menu", { name: "Item actions" }).count();
    const focused = () => page.evaluate(() => document.activeElement?.textContent);
    const openedFocus = await focused();
    if (keyboardMenu) {
      await page.keyboard.press("ArrowDown");
      assert.equal(await focused(), "Remove", name + " moves the context menu selection");
      await page.keyboard.press("Escape");
    }
    return { initial, edited, reset, retained, afterCancel, keyboardMenu, openedFocus, restoredFocus: await focused(), errors };
  } finally {
    await page.close();
  }
}

async function measure() {
  const rounded = n => Math.round(n * 10000) / 10000;
  return Promise.all(Array.from(document.querySelectorAll(".cell"), async cell => {
    const nodes = Array.from(cell.querySelectorAll("*"), el => {
      const box = el.getBoundingClientRect();
      const style = getComputedStyle(el);
      return [el.localName, el.getAttribute("class") ?? "", ...[box.x, box.y, box.width, box.height].map(rounded),
        style.transform, style.scale, style.translate, style.opacity, style.color, style.backgroundColor, style.borderRadius];
    });
    const canvases = await Promise.all(Array.from(cell.querySelectorAll("canvas"), async el => {
      const ctx = el.getContext("2d");
      if (!el.width || !el.height || !ctx) return [el.width, el.height];
      const pixels = ctx.getImageData(0, 0, el.width, el.height).data;
      const hash = new Uint8Array(await crypto.subtle.digest("SHA-256", pixels));
      return [el.width, el.height, Array.from(hash).join(".")];
    }));
    const animations = cell.getAnimations({ subtree: true }).map(animation => {
      const { duration, delay, easing, direction, iterations } = animation.effect.getTiming();
      return [animation.animationName ?? animation.transitionProperty, duration, delay, easing, direction, String(iterations), animation.effect.getKeyframes()];
    });
    return { control: cell.dataset.control, nodes, canvases, animations };
  }));
}

async function capture(name, browser) {
  const page = await browser.newPage({ viewport: { width: 840, height: 540 }, deviceScaleFactor: 1, colorScheme: "dark", reducedMotion: "no-preference" });
  const errors = [];
  page.on("pageerror", error => { errors.push(error.message); console.error(name, error); });
  const cdp = await page.context().newCDPSession(page);
  // Flush the compositor explicitly. Headless Shell exposes the full frame API.
  await cdp.send("Performance.enable");
  const { metrics } = await cdp.send("Performance.getMetrics");
  const origin = Math.ceil(metrics.find(metric => metric.name === "Timestamp").value * 1000);
  let elapsed = 0;
  const headlessFrames = await cdp.send("HeadlessExperimental.beginFrame", { frameTimeTicks: origin }).then(() => true, () => false);
  async function paint(screenshot = false) {
    if (headlessFrames) {
      const { screenshotData } = await cdp.send("HeadlessExperimental.beginFrame", {
        frameTimeTicks: origin + elapsed, interval: 16,
        ...(screenshot ? { screenshot: { format: "png" } } : {}),
      });
      if (screenshot) return Buffer.from(screenshotData, "base64");
    } else {
      const { data } = await cdp.send("Page.captureScreenshot", { format: "png", fromSurface: true });
      if (screenshot) return Buffer.from(data, "base64");
    }
  }
  await cdp.send("Animation.enable");
  await cdp.send("Animation.setPlaybackRate", { playbackRate: 0 });
  await page.addInitScript(installClock);
  await page.goto(url + "/" + name);
  await page.evaluate(() => window.fixtureReady || new Promise(resolve => window.addEventListener("fixture-ready", resolve, { once: true })));
  assert.equal(await page.locator(".cell").count(), 17);
  console.log(name, "mounted");
  const renderer = await page.evaluate(() => {
    const gl = document.createElement("canvas").getContext("webgl2");
    const ext = gl?.getExtension("WEBGL_debug_renderer_info");
    return ext ? gl.getParameter(ext.UNMASKED_RENDERER_WEBGL) : undefined;
  });
  if (noWebGL) assert.equal(renderer, undefined, "WebGL2 must be unavailable for the fallback run");
  else assert.match(renderer || "", /swiftshader/i, "Optics must use SwiftShader for both editions");

  console.log(name, renderer ?? "CSS/SVG fallback");
  const frames = new Map();
  async function advance(ms) {
    for (let i = 0; i < ms; i += 16) {
      elapsed += 16;
      await page.evaluate(() => window.advance(16));
      await paint();
    }
  }
  async function frame(label) {
    const geometry = await page.evaluate(measure);
    await paint();
    const pixels = await paint(true);
    frames.set(label, { pixels, geometry });
    console.log(name, label);
  }
  async function point(selector) {
    const rect = await page.locator(selector).boundingBox();
    assert(rect, selector + " must be visible");
    const center = { x: rect.x + rect.width / 2, y: rect.y + rect.height / 2 };
    await page.mouse.move(center.x, center.y);
    await paint();
    return center;
  }
  await advance(960);
  await frame("rest");
  const glass = await point('[data-control="Glass"] .lg-glass');
  await page.mouse.down();
  await advance(64);
  await frame("glass-press-64");
  await page.mouse.move(glass.x + 14, glass.y + 5);
  await advance(64);
  await frame("glass-stretch-64");
  await page.mouse.up();
  await advance(96);
  await frame("glass-release-96");
  await advance(640);

  const set = state => page.evaluate(update => window.setFixtureState(update), state);
  await set({ loading: true });
  await advance(64);
  await frame("loading-button-enter-64");
  await advance(160);
  await frame("loading-button-enter-224");
  await advance(448);
  await set({ loading: false });
  await advance(64);
  await frame("loading-button-exit-64");
  await advance(640);

  await point(".lg-switch");
  await page.mouse.down();
  await advance(48);
  await frame("switch-held-48");
  await advance(80);
  await frame("switch-held-128");
  await page.mouse.up();
  await advance(32);
  await frame("switch-release-32");
  await advance(96);
  await frame("switch-release-128");
  await advance(704);
  await point('.lg-segmented [role="radio"]:last-child');
  await page.mouse.down();
  await advance(96);
  await page.mouse.up();
  await advance(48);
  await frame("segment-selection-48");
  await advance(80);
  await frame("segment-selection-128");
  await advance(640);
  await point('.lg-slider input');
  await page.mouse.down();
  await advance(48);
  await frame("slider-held-48");
  await advance(96);
  await frame("slider-held-144");
  await page.mouse.up();
  await advance(640);
  await point('.lg-tab-bar [role="tab"]:last-child');
  await page.mouse.down();
  await advance(80);
  await frame("tab-held-80");
  await page.mouse.up();
  await advance(64);
  await frame("tab-release-64");
  await advance(640);
  await point('.lg-menu > button');
  await page.mouse.down();
  await advance(32);
  await paint();
  await page.mouse.up();
  await advance(32);
  await frame("menu-open-32");
  await advance(96);
  await frame("menu-open-128");
  await advance(640);
  await frame("menu-open-settled");
  assert.equal(await page.getByRole("switch").getAttribute("aria-checked"), "true");
  assert.equal(await page.locator('.lg-segmented [role="radio"]:last-child').getAttribute("aria-checked"), "true");
  assert.equal(await page.locator('.lg-tab-bar [role="tab"]:last-child').getAttribute("aria-selected"), "true");
  assert.equal(await page.getByRole("menu").count(), 1);
  await page.keyboard.press("Escape");
  await advance(640);
  for (const kind of ["Dialog", "Modal", "Sheet"]) {
    const label = kind.toLowerCase();
    const dialog = page.locator(`[data-control="${kind}"] dialog[open]`);
    const open = value => set({ overlay: { kind, open: value } });
    await open(true);
    await advance(48);
    assert.equal(await dialog.count(), 1);
    await frame(label + "-enter-48");
    await advance(112);
    await frame(label + "-enter-160");
    await open(false);
    await advance(64);
    await frame(label + "-exit-64");
    await open(true);
    await advance(80);
    await frame(label + "-reopen-80");
    await open(false);
    await advance(480);
    assert.equal(await dialog.count(), 0);
    await set({ overlay: null });
  }
  assert.deepEqual(errors, []);
  for (const [control, first, second] of [
    ["Glass", "glass-press-64", "glass-stretch-64"],
    ["Button", "loading-button-enter-64", "loading-button-enter-224"],
    ["Switch", "switch-held-48", "switch-held-128"],
    ["SegmentedControl", "segment-selection-48", "segment-selection-128"],
    ["Slider", "slider-held-48", "slider-held-144"],
    ["TabBar", "tab-held-80", "tab-release-64"],
    ["Menu", "menu-open-32", "menu-open-128"],
    ["Dialog", "dialog-enter-48", "dialog-enter-160"],
    ["Modal", "modal-enter-48", "modal-enter-160"],
    ["Sheet", "sheet-enter-48", "sheet-enter-160"],
  ]) {
    const state = label => frames.get(label).geometry.find(entry => entry.control === control).nodes;
    assert.notDeepEqual(state(first), state(second), name + " " + control + " must actually animate");
  }
  await page.close();
  return frames;
}

function compareFrame(label, a, b) {
  const expected = PNG.sync.read(a.pixels);
  const actual = PNG.sync.read(b.pixels);
  const diff = new PNG({ width: expected.width, height: expected.height });
  let changed = 0;
  let left = expected.width, top = expected.height, right = -1, bottom = -1;
  for (let i = 0; i < expected.data.length; i += 4) {
    if (expected.data.readUInt32BE(i) === actual.data.readUInt32BE(i)) continue;
    changed++;
    const x = i / 4 % expected.width, y = Math.floor(i / 4 / expected.width);
    left = Math.min(left, x); top = Math.min(top, y); right = Math.max(right, x); bottom = Math.max(bottom, y);
    diff.data.writeUInt32BE(0xff0099ff, i);
  }
  const controls = a.geometry.filter((control, i) => JSON.stringify(control) !== JSON.stringify(b.geometry[i])).map(c => c.control);
  if (!changed && !controls.length) return;
  return { label, changed, bounds: [left, top, right, bottom], controls, diff: PNG.sync.write(diff) };
}

let browser;
try {
  const executablePath = process.env.CHROMIUM_PATH || undefined;
  browser = await chromium.launch({ executablePath, args: ["--disable-webgl"] });
  const referenceInteractions = await interact("react", browser);
  const candidateInteractions = await interact("vue", browser);
  assert.deepEqual(candidateInteractions, referenceInteractions, "Form reset, switch activation, and keyboard menus match");
  assert.notDeepEqual(referenceInteractions.edited, referenceInteractions.initial);
  assert.deepEqual(referenceInteractions.reset, referenceInteractions.initial, "Reset restores the form values");
  assert.deepEqual(referenceInteractions.retained, { text: "Owner's value", check: "on", volume: "60", select: "two", radio: "two" });
  assert.equal(referenceInteractions.afterCancel, "true", "A canceled pointer doesn't swallow keyboard activation");
  assert.equal(referenceInteractions.keyboardMenu, 1);
  assert.equal(referenceInteractions.openedFocus, "Open");
  assert.equal(referenceInteractions.restoredFocus, "Item");
  assert.deepEqual(referenceInteractions.errors, []);
  console.log("Form, switch, and context menu interactions match.");
  await browser.close();

  browser = await chromium.launch({
    executablePath,
    args: [
      ...(noWebGL ? ["--disable-webgl"] : ["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"]),
      "--force-color-profile=srgb", "--disable-partial-raster", "--disable-gpu-compositing", "--disable-gpu-rasterization", "--disable-skia-runtime-opts",
      "--enable-begin-frame-control", "--deterministic-mode", "--run-all-compositor-stages-before-draw",
      "--disable-threaded-animation", "--disable-threaded-scrolling",
    ],
  });
  const reference = await capture("react", browser);
  const candidate = await capture("vue", browser);
  const failures = [];
  for (const [label, expected] of reference) {
    const actual = candidate.get(label);
    const result = compareFrame(label, expected, actual);
    if (!result) continue;
    const { diff, ...details } = result;
    failures.push(details);
    await Promise.all([
      writeFile(join(artifacts, label + "-react.png"), expected.pixels),
      writeFile(join(artifacts, label + "-vue.png"), actual.pixels),
      writeFile(join(artifacts, label + "-diff.png"), diff),
      writeFile(join(artifacts, label + "-geometry.json"), JSON.stringify({ react: expected.geometry, vue: actual.geometry }, null, 2)),
    ]);
  }
  assert.equal(failures.length, 0, 'Pixel or layout differences. Artifacts in ' + artifacts + '\n' + JSON.stringify(failures, null, 2));
  console.log('Identical RGBA pixels, layout and computed motion in all', reference.size, 'paired frames.');
} finally {
  await browser?.close();
  server.close();
}
