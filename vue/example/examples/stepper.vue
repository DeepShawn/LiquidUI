<script setup lang="ts">
import { ref } from "vue";
import { Stepper } from "@liquidui/vue";

const copies = ref(3);
</script>

<template>
  <div style="display: flex; align-items: center; gap: 12px">
    <span>Copies: {{ copies }}</span>
    <Stepper aria-label="Copies" v-model="copies" :min="1" :max="10" />
  </div>
</template>
