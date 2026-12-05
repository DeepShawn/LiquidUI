import { defineComponent, h, mergeProps, nextTick, shallowRef } from "vue";

export const path = shallowRef("/");

function currentUrl() {
  return new URL(location.hash.startsWith("#/") ? location.hash.slice(1) : "/", location.href);
}

function routePath(url: URL) {
  return url.pathname.replace(/\/+$/, "") || "/";
}

export function trackLocation() {
  let last = "";
  function read() {
    if (last === location.href) return;
    let url = currentUrl();
    if (routePath(url) === "/docs/backdrops") {
      history.replaceState(null, "", "#/docs/components/glass#backdrops");
      url = currentUrl();
    }
    last = location.href;
    path.value = routePath(url);
    const anchor = url.hash.slice(1);
    if (anchor) void nextTick(() => document.getElementById(anchor)?.scrollIntoView());
  }
  read();
  window.addEventListener("popstate", read);
  window.addEventListener("hashchange", read);
  return () => {
    window.removeEventListener("popstate", read);
    window.removeEventListener("hashchange", read);
  };
}

export const Link = defineComponent({
  name: "DocLink",
  inheritAttrs: false,
  props: { href: { type: String, required: true } },
  setup(props, { attrs, slots }) {
    const follow = (event: MouseEvent) => {
      if (event.defaultPrevented || event.button || event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) return;
      if (attrs.target === "_blank" || attrs.download !== undefined) return;
      event.preventDefault();
      const from = currentUrl();
      const next = new URL(props.href, from);
      if (routePath(next) === routePath(from) && next.search === from.search && next.hash === from.hash) return;
      history.pushState(null, "", `#${props.href}`);
      if (!next.hash) window.scrollTo(0, 0);
      window.dispatchEvent(new PopStateEvent("popstate"));
    };
    return () => h("a", mergeProps({ "aria-current": path.value === props.href ? "page" : undefined }, attrs, {
      href: `#${props.href}`,
      onClick: follow,
    }), slots.default?.());
  },
});
