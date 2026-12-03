<script setup lang="ts">
import { h } from "vue";
import { Button } from "@liquidui/vue";

const plus = h(
  "svg",
  {
    viewBox: "0 0 16 16",
    fill: "none",
    stroke: "currentColor",
    "stroke-width": 1.8,
    "stroke-linecap": "round",
    "aria-hidden": true,
  },
  [h("path", { d: "M8 3v10M3 8h10" })],
);
</script>

<template>
  <div style="display: flex; gap: 12px">
    <Button :icon="plus" aria-label="Add" />
    <Button :icon="plus">New note</Button>
  </div>
</template>
