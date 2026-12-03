<script setup lang="ts">
import { Select } from "@liquidui/vue";
</script>

<template>
  <Select
    aria-label="Appearance"
    default-value="auto"
    :items="[
      { value: 'auto', label: 'Automatic' },
      { value: 'light', label: 'Light' },
      { value: 'dark', label: 'Dark' },
    ]"
  />
</template>
