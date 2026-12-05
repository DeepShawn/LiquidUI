<script setup lang="ts">
import { computed, h, onMounted, onUnmounted, ref, watch } from "vue";
import { Toolbar, ToolbarTitle, type ToolbarEntry } from "@liquidui/vue";
import { useVersion } from "../version";
import { path } from "../router";
import { Symbol as DocSymbol } from "./symbol";

const props = defineProps<{ title: string }>();
const version = useVersion();
const scheme = matchMedia("(prefers-color-scheme: dark)");
const theme = ref(document.documentElement.dataset.theme || (scheme.matches ? "dark" : "light"));
function followSystem() {
  if (!document.documentElement.dataset.theme) theme.value = scheme.matches ? "dark" : "light";
}
function toggleTheme() {
  theme.value = theme.value === "dark" ? "light" : "dark";
  document.documentElement.dataset.theme = theme.value;
  try { localStorage.setItem("glisse-theme", theme.value); } catch { /* private browsing */ }
}
onMounted(() => scheme.addEventListener("change", followSystem));
onUnmounted(() => scheme.removeEventListener("change", followSystem));

const named = ref(false);
onMounted(() => {
  watch(path, (_, __, cleanup) => {
    const heading = document.querySelector(".site-page h1");
    const bar = document.querySelector<HTMLElement>(".site-bar");
    if (!heading || !bar) { named.value = true; return; }
    const depth = bar.offsetHeight;
    named.value = heading.getBoundingClientRect().bottom < depth;
    const observer = new IntersectionObserver(entries => {
      named.value = !entries.at(-1)?.isIntersecting;
    }, { rootMargin: `${-depth}px 0px 0px` });
    observer.observe(heading);
    cleanup(() => observer.disconnect());
  }, { immediate: true, flush: "post" });
});

const stars = ref<number | null>(null);
try {
  const saved = Number(localStorage.getItem("glisse-stars"));
  if (saved > 0 && Number.isInteger(saved)) stars.value = saved;
} catch { /* private browsing */ }
const count = new Intl.NumberFormat("en", { notation: "compact", maximumFractionDigits: 1 });
onMounted(async () => {
  try {
    const response = await fetch("https://api.github.com/repos/0kzh/glisse");
    if (!response.ok) return;
    const { stargazers_count } = await response.json();
    if (typeof stargazers_count !== "number") return;
    stars.value = stargazers_count;
    localStorage.setItem("glisse-stars", String(stargazers_count));
  } catch { /* the link works offline with the last known count */ }
});

const github = () => h("svg", { viewBox: "0 0 16 16", fill: "currentColor", "aria-hidden": true }, [
  h("path", { d: "M8 .2a8 8 0 0 0-2.5 15.600c.4.100.5-.2.5-.4v-1.400c-2.200.5-2.700-1-2.700-1-.4-.9-.9-1.200-.9-1.200-.7-.5.100-.5.100-.5.800.100 1.200.800 1.200.800.700 1.200 1.900.900 2.300.700.100-.5.300-.9.500-1.100-1.800-.2-3.600-.9-3.600-4 0-.900.300-1.600.800-2.100-.100-.2-.4-1 .100-2.100 0 0 .700-.2 2.200.800a7.600 7.600 0 0 1 4 0c1.500-1 2.200-.8 2.200-.8.400 1.100.200 1.900.100 2.100.5.600.800 1.300.800 2.100 0 3.100-1.900 3.700-3.700 3.900.300.300.600.800.600 1.500v2.200c0 .2.100.5.600.4A8 8 0 0 0 8 .2z" }),
]);
const items = computed<ToolbarEntry[]>(() => [
  h(ToolbarTitle, {
    key: path.value, class: "site-title", "data-named": named.value || undefined,
    "aria-hidden": !named.value || undefined, title: props.title,
  }),
  "spacer",
  [
    {
      label: "Install LiquidUI for Vue",
      icon: h("span", { class: "site-package" }, [h(DocSymbol, { name: "package" }), version.value]),
      href: "#/docs/installation",
    },
    {
      label: stars.value === null ? "GitHub" : `GitHub, ${stars.value.toLocaleString("en")} stars`,
      icon: stars.value === null ? github() : h("span", { class: "site-stars" }, [github(), count.format(stars.value).toLowerCase()]),
      href: "https://github.com/0kzh/glisse", target: "_blank",
    },
    { label: `Use the ${theme.value === "dark" ? "light" : "dark"} theme`, icon: h(DocSymbol, { name: "halves" }), onSelect: toggleTheme },
  ],
]);
</script>

<template>
  <Toolbar aria-label="Site" class="site-bar" :items="items" />
</template>
