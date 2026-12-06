import assert from "node:assert/strict";
import { createServer } from "node:http";
import { readFile, readdir } from "node:fs/promises";
import { extname, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { chromium } from "playwright";

const repo = fileURLToPath(new URL("../", import.meta.url));
const nativePages = JSON.parse(await readFile(resolve(repo, "native/assets/showcase.json"), "utf8")).pages;
const editions = {
  React: resolve(repo, "site/dist"),
  Vue: resolve(repo, "vue/example/dist"),
};
const contentTypes = {
  ".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".png": "image/png",
  ".webp": "image/webp", ".svg": "image/svg+xml", ".woff2": "font/woff2", ".woff": "font/woff",
};

const server = createServer(async (request, response) => {
  const path = new URL(request.url, "http://localhost").pathname;
  const vue = path.startsWith("/vue/");
  const mount = vue ? editions.Vue : editions.React;
  const relative = vue ? path.slice("/vue/".length) : path.slice(1);
  const extension = extname(relative);
  const file = resolve(mount, extension ? relative : "index.html");
  if (!file.startsWith(mount + sep)) return response.writeHead(404).end();
  try {
    response.writeHead(200, { "Content-Type": contentTypes[extname(file)] || "application/octet-stream" });
    response.end(await readFile(file));
  } catch {
    response.end();
  }
});
await new Promise(resolveListen => server.listen(0, "127.0.0.1", resolveListen));
const root = `http://127.0.0.1:${server.address().port}`;

function url(edition, path) {
  return edition === "React" ? root + path : root + "/vue/#" + path;
}

function diagnostics(body) {
  return body.evaluate(el => [...el.querySelectorAll("figure.preview")].map(preview => {
    const stage = preview.querySelector(".preview-stage");
    const selected = preview.querySelector(".swatches button[aria-pressed=true]");
    return { height: stage?.getBoundingClientRect().height, wallpaper: selected?.getAttribute("aria-label"),
      window: stage?.classList.contains("preview-window") };
  }));
}

async function visit(page, edition, route) {
  await page.goto(url(edition, route.path));
  await page.getByRole("heading", { level: 1, name: route.title, exact: true }).waitFor();
}

async function anchors(page) {
  return page.locator(".site-nav a").evaluateAll(links => links.map(link => ({
    title: link.textContent.trim(),
    path: link.hash.startsWith("#/") ? link.hash.slice(1) : link.pathname,
  })));
}

async function overlay(page, edition, route, index, button, name) {
  await visit(page, edition, route);
  const trigger = page.locator(".preview-stage").nth(index).getByRole("button", { name: button, exact: true });
  await trigger.press("Enter");
  const dialog = page.getByRole("dialog", { name, exact: true });
  await dialog.waitFor();
  const state = {
    accessibility: await dialog.ariaSnapshot(),
    focusInside: await dialog.evaluate(el => el.contains(document.activeElement)),
  };
  await page.keyboard.press("Escape");
  await dialog.waitFor({ state: "hidden" });
  assert(await trigger.evaluate(el => el === document.activeElement), edition + " restores focus after closing " + name);
  return state;
}

const browser = await chromium.launch({ executablePath: process.env.CHROMIUM_PATH || undefined, args: ["--disable-webgl"] });
try {
  const failures = [];
  async function open(edition, viewport, mobile = false) {
    const page = await browser.newPage({ viewport, hasTouch: mobile, isMobile: mobile, reducedMotion: "reduce", colorScheme: "light" });
    page.on("pageerror", error => failures.push(edition + ": " + error.message));
    await page.route("https://registry.npmjs.org/glisse/latest", route => route.fulfill({ json: { version: "1.0.9" } }));
    await page.route("https://api.github.com/repos/0kzh/glisse", route => route.fulfill({ json: { stargazers_count: 1923 } }));
    await visit(page, edition, nativePages[0]);
    const version = page.locator(".brand-version");
    await version.filter({ hasText: "1.0.9" }).waitFor({ state: "attached" });
    return page;
  }

  const react = await open("React", { width: 1280, height: 850 });
  const vue = await open("Vue", { width: 1280, height: 850 });
  const routes = await anchors(react);
  assert.deepEqual(await anchors(vue), routes, "Vue sidebar navigation");
  assert.deepEqual(nativePages.slice(0, -1).map(({ path, title }) => ({ title, path })), routes, "Native sidebar catalogue");

  const names = new Set(nativePages.flatMap(route => route.examples.map(example => example.id)));
  const source = (await readdir(resolve(repo, "site/src/examples"))).filter(name => name.endsWith(".tsx")).map(name => name.slice(0, -4));
  assert.deepEqual([...names].sort(), source.sort(), "Native catalogue covers every React example");
  assert.deepEqual((await readdir(resolve(repo, "vue/example/examples"))).filter(name => name.endsWith(".vue")).map(name => name.slice(0, -4)).sort(),
    source, "Vue catalogue covers every React example");

  for (const route of nativePages) {
    await Promise.all([visit(react, "React", route), visit(vue, "Vue", route)]);
    const [baseline, candidate] = await Promise.all([diagnostics(react.locator(".site-page")), diagnostics(vue.locator(".site-page"))]);
    assert.deepEqual(candidate, baseline, route.path + " Vue preview geometry and backdrops");
    assert.equal(route.examples.length, baseline.length, route.path + " native preview count");
    assert.deepEqual(route.examples.map(example => example.height), baseline.map(stage => stage.height), route.path + " native preview heights");
    for (const [index, example] of route.examples.entries()) {
      const [reactTree, vueTree] = await Promise.all([react, vue].map(page => page.locator(".preview-stage").nth(index).ariaSnapshot()));
      assert.equal(vueTree, reactTree, example.id + " accessible preview content");
    }
  }
  for (const [id, button, name] of [
    ["dialog", "Delete…", "Delete “Notes”?"],
    ["modal", "New project…", "New project"],
    ["sheet-snap", "Open sheet", "Places"],
  ]) {
    const route = nativePages.find(route => route.examples.some(example => example.id === id));
    const index = route.examples.findIndex(example => example.id === id);
    const [reference, candidate] = await Promise.all([
      overlay(react, "React", route, index, button, name),
      overlay(vue, "Vue", route, index, button, name),
    ]);
    assert(reference.focusInside, name + " takes focus on open");
    assert.deepEqual(candidate, reference, name + " has the same accessible content and focus");
  }
  await react.close();
  await vue.close();

  for (const edition of Object.keys(editions)) {
    const page = await open(edition, { width: 390, height: 844 }, true);
    const nav = page.locator(".site > .lg-sidebar");
    await nav.getByRole("button", { name: "Toggle Sidebar" }).first().tap();
    const search = nav.getByRole("searchbox", { name: "Find a page" });
    await search.fill("Combobox");
    await nav.getByRole("link", { name: "Combobox", exact: true }).tap();
    await page.getByRole("heading", { level: 1, name: "Combobox" }).waitFor();
    assert.equal(await nav.getAttribute("data-state"), "collapsed", edition + " closes the mobile sidebar after navigation");
    await page.goBack();
    await page.getByRole("heading", { level: 1, name: "Introduction" }).waitFor();
    const preview = page.locator(".preview").first();
    await preview.getByRole("tab", { name: "Library" }).tap();
    assert.equal(await preview.getByRole("tab", { name: "Library" }).getAttribute("aria-selected"), "true", edition + " touch tab");
    await preview.getByRole("button", { name: "Plain" }).tap();
    await preview.locator(".backdrop-plain").waitFor();
    await preview.getByRole("radio", { name: "Code" }).tap();
    assert.match(await preview.locator("pre").textContent(), edition === "Vue" ? /@liquidui\/vue/ : /"glisse"/);
    await page.getByRole("button", { name: "Use the dark theme" }).tap();
    assert.equal(await page.locator("html").getAttribute("data-theme"), "dark", edition + " theme");
    await page.close();
  }
  assert.deepEqual(failures, []);
  console.log(`${nativePages.length} routes and ${names.size} examples align. React and Vue mobile navigation, touch controls, code and theme work.`);
} finally {
  await browser.close();
  await new Promise(resolveClose => server.close(resolveClose));
}
