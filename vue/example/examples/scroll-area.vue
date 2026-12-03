<script setup lang="ts">
import { h, computed } from "vue";
import { ScrollArea, Toolbar, ToolbarTitle } from "@liquidui/vue";

const notes = [
  "Glass that's held in the bar bends what scrolls under it.",
  "What passes behind the bar goes out of focus, and fades by more than half.",
  "It ends in a line at the bar's foot, which shows once anything has passed under.",
  "The scroller starts below the bar, so it's never softened with the rest.",
];
const toolbarItems = computed(() => [
  h(ToolbarTitle, { title: "Notes", subtitle: "24 notes" }),
  "spacer",
  [
    {
      label: "New Note",
      icon: h(
        "svg",
        {
          viewBox: "0 0 18 18",
          width: "18",
          height: "18",
          fill: "none",
          stroke: "currentColor",
          "stroke-width": "1.5",
          "stroke-linecap": "round",
        },
        [h("path", { d: "M9 3.500v11M3.500 9h11" })],
      ),
    },
  ],
]);
</script>

<template>
  <div
    style="
      position: relative;
      display: flex;
      flex-direction: column;
      width: 420px;
      height: 320px;
      border-radius: 14px;
      overflow: hidden;
      background: var(--bg);
      color: var(--fg);
      border: 1px solid var(--line);
      box-shadow: 0 12px 40px rgb(0 0 0 / 0.12);
      font-size: 14px;
    "
  >
    <Toolbar
      aria-label="Notes"
      style="position: absolute; inset: 0 0 auto; z-index: 1; padding: 12px 12px 8px"
      :items="toolbarItems"
    />
    <ScrollArea :bar="56">
      <div style="padding: 4px 16px 16px">
        <p
          v-for="(_, index) in 24"
          :key="index"
          style="margin: 0; padding: 10px 0; border-bottom: 1px solid color-mix(in srgb, currentColor 10%, transparent)"
        >
          <strong style="display: block; font-weight: 600">Note {{ index + 1 }}</strong>
          <span style="opacity: 0.6">{{ notes[index % notes.length] }}</span>
        </p>
      </div>
    </ScrollArea>
  </div>
</template>
