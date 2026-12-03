import { createElement as h } from "react";
import { createRoot } from "react-dom/client";
import { flushSync } from "react-dom";
import * as ui from "../dist/index.js";
import { fixture } from "./fixtures.mjs";

export function mount(app) {
  const root = createRoot(app);
  const cells = fixture((name, props, label) =>
    h("div", { className: "cell", key: props["aria-label"] ?? label, "data-control": name }, h(ui[name], props, label)));
  flushSync(() => root.render(h("div", { id: "board" }, cells)));
}
