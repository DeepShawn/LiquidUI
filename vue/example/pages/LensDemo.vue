<script setup lang="ts">
import { reactive } from "vue";
import { Slider } from "@liquidui/vue";
import Preview from "../ui/Preview.vue";
import Lens from "../examples/lens.vue";
import code from "../examples/lens.vue?raw";

defineProps<{ height?: number }>();
const lens = reactive({ size: 150, depth: 0.55, bend: 1.7, dispersion: 1.4, zoom: 1.29, blur: 0 });
const settings = [
  { name: "size", label: "Size", min: 80, max: 240, step: 2, places: 0 },
  { name: "depth", label: "Depth", min: 0.05, max: 1, step: 0.01, places: 2 },
  { name: "bend", label: "Bend", min: -1, max: 3, step: 0.05, places: 2 },
  { name: "dispersion", label: "Dispersion", min: 0, max: 3, step: 0.05, places: 2 },
  { name: "zoom", label: "Zoom", min: 1, max: 2, step: 0.01, places: 2 },
  { name: "blur", label: "Frost", min: 0, max: 12, step: 0.5, places: 1 },
] as const;
</script>

<template>
  <div class="lens-settings" role="group" aria-label="Lens">
    <div v-for="{ name, label, min, max, step, places } in settings" :key="name">
      <span>{{ label }}<output>{{ lens[name].toFixed(places) }}</output></span>
      <Slider v-model="lens[name]" :aria-label="label" :min="min" :max="max" :step="step" />
    </div>
  </div>
  <Preview :code="code" scene="sky" :height="height ?? 420"><Lens v-bind="lens" /></Preview>
</template>
