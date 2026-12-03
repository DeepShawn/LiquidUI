import { createElement as h } from "react";
import { createRoot } from "react-dom/client";
import { flushSync } from "react-dom";
import * as ui from "../dist/index.js";
import { fixture } from "./fixtures.mjs";

export function mount(board) {
  const root = createRoot(board);
  flushSync(() => root.render(fixture((name, props, label) =>
    h("div", { className: "cell", key: props["aria-label"] ?? label, "data-control": name }, h(ui[name], props, label)))));
}
