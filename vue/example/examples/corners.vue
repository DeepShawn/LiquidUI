<script setup lang="ts">
import { Button, Glass, SegmentedControl } from "@liquidui/vue";

const ranges = [
  { value: "day", label: "Day" },
  { value: "week", label: "Week" },
  { value: "month", label: "Month" },
];

const { shape = "squircle" } = defineProps<{ shape?: string }>();
</script>

<template>
  <div :style="{ '--lg-corner-shape': shape, display: 'grid', justifyItems: 'center', gap: '20px' }">
    <Glass variant="clear" aria-hidden="true" style="width: 240px; height: 120px; border-radius: 44px" />
    <Button>Continue</Button>
    <SegmentedControl aria-label="Range" :items="ranges" default-value="week" />
  </div>
</template>
