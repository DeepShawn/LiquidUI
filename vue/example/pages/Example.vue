<script setup lang="ts">
import { computed, type Component } from "vue";
import type { Scene, WallpaperName } from "../backdrops/wallpaper";
import Preview from "../ui/Preview.vue";

const props = defineProps<{
  name: string;
  scene?: Scene;
  without?: WallpaperName[];
  height?: number;
  bleed?: boolean;
}>();
const demos = import.meta.glob<Component>("../examples/*.vue", { eager: true, import: "default" });
const sources = import.meta.glob<string>("../examples/*.vue", { eager: true, query: "?raw", import: "default" });
const file = computed(() => `../examples/${props.name}.vue`);
</script>

<template>
  <Preview :code="sources[file]!" :scene="scene" :without="without" :height="height" :bleed="bleed">
    <component :is="demos[file]" />
  </Preview>
</template>
