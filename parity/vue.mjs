import { createApp, h, nextTick, shallowRef } from "vue";
import * as ui from "../vue/dist/index.js";
import { fixture, interactionFixture, overlayFixture } from "./fixtures.mjs";

export function mount(app) {
  if (location.search === "?interactions") {
    const draw = (name, props, children) => ui[name]
      ? h(ui[name], props, children && { default: () => children })
      : h(name, props, children);
    createApp({ render: () => interactionFixture(draw) }).mount(app);
    return;
  }
  const draw = (name, props, label) =>
    h("div", { class: "cell", "data-control": name }, [
      h(ui[name], props, label == null ? undefined : { default: () => label }),
    ]);
  const state = shallowRef({ loading: false, overlay: null });
  window.setFixtureState = update => {
    state.value = { ...state.value, ...update };
    return nextTick();
  };
  createApp({
    render: () => [
      h("div", { id: "board" }, fixture(draw, state.value.loading)),
      overlayFixture(draw, state.value.overlay),
    ],
  }).mount(app);
}
