import { defineComponent, h, nextTick, shallowRef } from "vue";

export const path = shallowRef("/");

// Hash routes keep both editions on their own static index.html, including on refresh.
function readLocation() {
  const target = location.hash.startsWith("#/") ? location.hash.slice(1) : "/";
  const url = new URL(target, location.origin);
  path.value = url.pathname.replace(/\/+$/, "") || "/";
  if (path.value === "/docs/backdrops") {
    location.replace("#/docs/components/glass#backdrops");
    return;
  }
  void nextTick(() => {
    if (url.hash) document.getElementById(url.hash.slice(1))?.scrollIntoView();
    else window.scrollTo(0, 0);
  });
}

export function trackLocation() {
  readLocation();
  window.addEventListener("hashchange", readLocation);
  return () => window.removeEventListener("hashchange", readLocation);
}

export const Link = defineComponent({
  name: "DocLink",
  props: { href: { type: String, required: true } },
  setup(props, { slots }) {
    return () => h("a", {
      href: `#${props.href}`,
      "aria-current": path.value === props.href ? "page" : undefined,
    }, slots.default?.());
  },
});
