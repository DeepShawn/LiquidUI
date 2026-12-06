// Read every page of the built Web React showcase (site/dist) and write what
// it says, in order, to native/assets/showcase.json: headings, paragraphs with
// their inline code and links, lists, highlighted code, tables, previews and
// the pager. The native apps lay those blocks out with the site's own metrics.
//
//   npm ci --prefix site && npm run web:build
//   npm ci --prefix parity
//   node native/tools/extract-showcase.mjs
import { createServer } from "node:http";
import { createRequire } from "node:module";
import { readFile, writeFile } from "node:fs/promises";
import { extname, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const repo = fileURLToPath(new URL("../../", import.meta.url));
const require = createRequire(resolve(repo, "parity/package.json"));
const { chromium } = require("playwright");
const catalogue = resolve(repo, "native/assets/showcase.json");
const mount = resolve(repo, "site/dist");
const types = {
  ".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".png": "image/png",
  ".webp": "image/webp", ".svg": "image/svg+xml", ".woff2": "font/woff2",
};

const server = createServer(async (request, response) => {
  const path = new URL(request.url, "http://localhost").pathname.slice(1);
  const file = resolve(mount, extname(path) ? path : "index.html");
  if (!file.startsWith(mount + sep)) return response.writeHead(404).end();
  try {
    const body = await readFile(file);
    response.writeHead(200, { "Content-Type": types[extname(file)] || "application/octet-stream" }).end(body);
  } catch {
    response.writeHead(404).end();
  }
});
await new Promise(done => server.listen(0, "127.0.0.1", done));
const origin = `http://127.0.0.1:${server.address().port}`;

const stored = JSON.parse(await readFile(catalogue, "utf8"));
const previous = Array.isArray(stored) ? stored : stored.pages;
const known = new Map(previous.flatMap(page => page.examples.map(example => [example.id, example])));
const sources = new Map();
for (const id of known.keys()) {
  sources.set(id, (await readFile(resolve(repo, "site/src/examples", id + ".tsx"), "utf8")).trim());
}

// What a code block shows: its lines, each a list of [text, sugar-high token kind].
const readCode = block => {
  const element = block.querySelector("pre > code");
  const lines = element.querySelectorAll(".sh__line");
  if (!lines.length) return { code: element.textContent.split("\n").map(line => [[line, "plain"]]), plain: true };
  return {
    code: [...lines].map(line => [...line.childNodes].map(token => {
      const kind = token.className?.match?.(/sh__token--(\w+)/)?.[1] ?? "plain";
      return [token.textContent.replace(/\n/g, ""), kind];
    }).filter(([text]) => text)),
  };
};

const browser = await chromium.launch({ executablePath: process.env.CHROMIUM_PATH || undefined });
const page = await browser.newPage({ viewport: { width: 1280, height: 850 }, reducedMotion: "reduce" });
// Offline, as the native apps are: the build's own version and no star count.
await page.route(/registry\.npmjs\.org|api\.github\.com/, route => route.abort());
await page.addInitScript({ content: "window.__readCode = " + readCode.toString() });

await page.goto(origin + "/");
await page.locator("h1").waitFor();
const routes = await page.locator(".site-nav a").evaluateAll(links => links.map(link => ({
  path: link.pathname, title: link.textContent.trim(),
  section: link.closest(".lg-sidebar-group")?.querySelector(".lg-sidebar-group-label")?.textContent.trim() ?? "",
})));
const tryout = previous.at(-1);
routes.push({ path: tryout.path, title: tryout.title, section: "" });
const sections = [...new Set(routes.filter(route => route.section).map(route => route.section))];
const version = await page.locator(".brand-version").textContent();

const pages = [];
for (const route of routes) {
  await page.goto(origin + route.path);
  await page.getByRole("heading", { level: 1, name: route.title, exact: true }).waitFor();
  const read = await page.evaluate(() => {
    const runs = node => {
      const out = [];
      const walk = (element, style, href) => {
        for (const child of element.childNodes) {
          if (child.nodeType === Node.TEXT_NODE) {
            const text = child.textContent.replace(/\s+/g, " ");
            if (text) out.push(href ? { text, style, href } : { text, style });
          } else if (child.nodeType === Node.ELEMENT_NODE) {
            const tag = child.tagName;
            const next = tag === "CODE" ? style | 1 : tag === "A" ? style | 2 : tag === "STRONG" || tag === "B" ? style | 4 : tag === "EM" ? style | 8 : style;
            walk(child, next, tag === "A" ? child.getAttribute("href") : href);
          }
        }
      };
      walk(node, 0, null);
      // Spaces between inline elements fold as the browser folds them.
      const merged = [];
      for (const run of out) {
        const last = merged.at(-1);
        if (last && last.style === run.style && last.href === run.href) last.text += run.text;
        else merged.push({ ...run });
      }
      if (merged.length) {
        merged[0].text = merged[0].text.replace(/^ /, "");
        merged.at(-1).text = merged.at(-1).text.replace(/ $/, "");
      }
      return merged.filter(run => run.text).map(run => run.href ? [run.text, run.style, run.href] : [run.text, run.style]);
    };
    const blocks = [];
    let previews = 0;
    const visit = element => {
      for (const child of element.children) {
        const tag = child.tagName;
        const kind = child.classList;
        if (tag === "HEADER") continue;
        if (tag === "SECTION") visit(child);
        else if (tag === "H2" || tag === "H3") blocks.push({ [tag.toLowerCase()]: child.textContent.trim() });
        else if (tag === "P") blocks.push({ p: runs(child) });
        else if (tag === "UL") blocks.push({ ul: [...child.children].map(runs) });
        else if (kind.contains("code")) blocks.push(window.__readCode(child));
        else if (kind.contains("lens-settings")) blocks.push({ settings: true });
        else if (kind.contains("preview")) blocks.push({ preview: previews++ });
        else if (kind.contains("props")) {
          const head = [...child.querySelectorAll("thead th")].map(th => th.textContent.trim());
          const rows = [...child.querySelectorAll("tbody tr")].map(tr => [...tr.children].map(td => {
            const parts = [];
            for (const node of td.childNodes) {
              if (node.nodeType === Node.TEXT_NODE) {
                if (node.textContent.trim()) parts.push({ text: node.textContent.trim() });
              } else if (node.tagName === "CODE") parts.push({ code: node.textContent });
              else if (node.tagName === "P") parts.push({ p: runs(node) });
            }
            return parts;
          }));
          blocks.push({ table: { head, rows } });
        } else throw new Error("Unknown block " + tag + "." + child.className);
      }
    };
    const article = document.querySelector(".site-page article.page");
    visit(article);
    const pager = [...document.querySelectorAll(".site-page .pager > *")].map(side =>
      side.tagName === "A" ? { path: side.pathname, label: side.textContent.trim() } : null);
    return { lead: article.querySelector("header .lead").textContent.trim(), blocks, pager, previews };
  });

  // Each preview's example, told by the source its Code tab shows.
  const examples = [];
  const figures = page.locator(".site-page figure.preview");
  for (let index = 0; index < read.previews; ++index) {
    const figure = figures.nth(index);
    const height = await figure.locator(".preview-stage").evaluate(stage => stage.getBoundingClientRect().height);
    const scenes = await figure.locator(".swatches button").evaluateAll(buttons =>
      buttons.map(button => ({ label: button.getAttribute("aria-label"), pressed: button.getAttribute("aria-pressed") === "true" })));
    const bleed = await figure.locator(".preview-window").count() > 0;
    await figure.getByRole("radio", { name: "Code" }).click();
    const text = (await figure.locator("pre").textContent()).trim();
    const source = await figure.locator(".code").evaluate(block => window.__readCode(block).code);
    await figure.getByRole("radio", { name: "Preview" }).click();
    // An example keeps the name the page gives it (glass-lens shows the lens's own source).
    const named = previous.find(other => other.path === route.path)?.examples[index]?.id;
    const id = named && sources.has(named) ? named : [...sources].find(([, source]) => source === text)?.[0];
    if (!id) throw new Error(route.path + ": preview " + index + " shows a source no example has");
    const names = { Ventura: "ventura", Sonoma: "sonoma", "iPadOS 26": "ipad", Sky: "sky", Plain: "plain" };
    const offered = scenes.map(scene => names[scene.label]);
    const chosen = scenes.find(scene => scene.pressed);
    const example = { id, height, code: source, scene: chosen ? names[chosen.label] : known.get(id).scene };
    // With no swatches it's shown over its one scene alone.
    const without = ["ventura", "sonoma", "ipad", "sky"].filter(name => scenes.length ? !offered.includes(name) : name !== example.scene);
    if (without.length) example.without = without;
    if (bleed) example.bleed = true;
    examples.push(example);
  }
  const index = path => routes.findIndex(other => other.path === path);
  pages.push({
    path: route.path, title: route.title, lead: read.lead, section: sections.indexOf(route.section),
    examples, blocks: read.blocks,
    pager: read.pager.map(side => side && { page: index(side.path), label: side.label }),
  });
}
await browser.close();
server.close();

await writeFile(catalogue, JSON.stringify({ version, sections, pages }, null, 1) + "\n");
console.log(`${pages.length} pages, ${pages.reduce((sum, page) => sum + page.examples.length, 0)} previews and ${
  pages.reduce((sum, page) => sum + page.blocks.length, 0)} blocks written to native/assets/showcase.json`);
