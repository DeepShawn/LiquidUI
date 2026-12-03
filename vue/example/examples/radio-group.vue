<script setup lang="ts">
import { RadioGroup } from "@liquidui/vue";
</script>

<template>
  <RadioGroup
    aria-label="Appearance"
    default-value="auto"
    :items="[
      { value: 'light', label: 'Light' },
      { value: 'dark', label: 'Dark' },
      { value: 'auto', label: 'Automatic' },
    ]"
  />
</template>
