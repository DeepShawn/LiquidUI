import { createElement as h, Fragment } from "react";
import { createRoot } from "react-dom/client";
import { flushSync } from "react-dom";
import * as ui from "../dist/index.js";
import { fixture, interactionFixture, overlayFixture } from "./fixtures.mjs";

export function mount(app) {
  const root = createRoot(app);
  if (location.search === "?interactions") {
    const draw = (name, props, children) => h(ui[name] ?? name, props, ...(children ?? []));
    flushSync(() => root.render(interactionFixture(draw)));
    return;
  }
  const draw = (name, props, label) =>
    h("div", { className: "cell", key: props["aria-label"] ?? label, "data-control": name }, h(ui[name], props, label));
  let state = { loading: false, overlay: null };
  const render = () => h(Fragment, null, h("div", { id: "board" }, fixture(draw, state.loading)), overlayFixture(draw, state.overlay));
  window.setFixtureState = update => {
    state = { ...state, ...update };
    flushSync(() => root.render(render()));
  };
  flushSync(() => root.render(render()));
}
