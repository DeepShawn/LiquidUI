<script setup lang="ts">
import { computed, ref } from "vue";
import { Slider } from "@liquidui/vue";
import Corners from "../examples/corners.vue";
import source from "../examples/corners.vue?raw";
import Preview from "../ui/Preview.vue";

const squircle = ref(1);
const shape = computed(() => squircle.value <= 0 ? "round" : squircle.value >= 1 ? "squircle" : `superellipse(${(1 + squircle.value).toFixed(2)})`);
</script>

<template>
  <div class="lens-settings" role="group" aria-label="Corners">
    <div>
      <span>Squircle<output>{{ shape }}</output></span>
      <Slider v-model="squircle" aria-label="Squircle" :min="0" :max="1" :step="0.05" />
    </div>
  </div>
  <Preview :code="source" scene="sky" :height="400">
    <Corners :shape="shape" />
  </Preview>
</template>
