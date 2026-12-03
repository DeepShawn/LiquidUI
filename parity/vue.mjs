import { createApp, h } from "vue";
import * as ui from "../vue/dist/index.js";
import { fixture } from "./fixtures.mjs";

export function mount(app) {
  createApp({
    render: () => h("div", { id: "board" }, fixture((name, props, label) =>
      h("div", { class: "cell", "data-control": name }, [
        h(ui[name], props, label == null ? undefined : { default: () => label }),
      ]))),
  }).mount(app);
}
