<script setup lang="ts">
import { h, ref, computed } from "vue";
import { SearchField, Toolbar, ToolbarTitle } from "@liquidui/vue";

const icon = (d: string) =>
  h(
    "svg",
    {
      viewBox: "0 0 18 18",
      fill: "none",
      stroke: "currentColor",
      "stroke-width": "1.6",
      "stroke-linecap": "round",
      "stroke-linejoin": "round",
      "aria-hidden": "true",
    },
    [h("path", { d })],
  );
const view = ref("grid");
const toolbarItems = computed(() => [
  [
    { label: "Back", icon: icon("M11 4 6 9l5 5") },
    { label: "Forward", icon: icon("m7 4 5 5-5 5"), disabled: true },
  ],
  h(ToolbarTitle, { title: "Library", subtitle: "24 albums" }),
  "spacer",
  [
    {
      label: "Grid",
      icon: icon("M3.5 3.5h4v4h-4zM10.5 3.5h4v4h-4zM3.5 10.5h4v4h-4zM10.5 10.5h4v4h-4z"),
      pressed: view.value === "grid",
      onSelect: () => {
        view.value = "grid";
      },
    },
    {
      label: "List",
      icon: icon("M6.5 5h8M6.5 9h8M6.5 13h8M3.5 5h.01M3.5 9h.01M3.5 13h.01"),
      pressed: view.value === "list",
      onSelect: () => {
        view.value = "list";
      },
    },
  ],
  [
    { label: "Share", icon: icon("M9 11V2.5M6 5l3-3 3 3M4.5 8.5v6h9v-6") },
    { label: "Add", icon: icon("M9 3.5v11M3.5 9h11") },
  ],
  h(SearchField, { "aria-label": "Search", placeholder: "Search", style: { width: "150px" } }),
]);
</script>

<template>
  <Toolbar aria-label="Library" style="width: min(100%, 560px)" :items="toolbarItems" />
</template>
