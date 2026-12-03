<script setup lang="ts">
import { ref } from "vue";
import { SegmentedControl } from "@liquidui/vue";

const items = [
  { value: "day", label: "Day" },
  { value: "week", label: "Week" },
  { value: "month", label: "Month" },
];

const range = ref("week");
</script>

<template>
  <SegmentedControl aria-label="Range" :items="items" v-model="range" />
</template>
