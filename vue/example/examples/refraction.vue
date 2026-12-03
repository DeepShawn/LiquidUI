<script setup lang="ts">
import { ref } from "vue";
import { Glass, SegmentedControl } from "@liquidui/vue";

const refraction = ref("on");
</script>

<template>
  <div :data-glisse-refraction="refraction" style="display: grid; justify-items: center; gap: 20px">
    <Glass variant="clear" aria-hidden="true" style="width: 240px; height: 120px; border-radius: 36px" />
    <SegmentedControl
      aria-label="Refraction"
      :items="[
        { value: 'on', label: 'On' },
        { value: 'off', label: 'Off' },
      ]"
      v-model="refraction"
    />
  </div>
</template>
