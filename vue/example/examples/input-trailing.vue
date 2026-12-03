<script setup lang="ts">
import { Input } from "@liquidui/vue";
</script>

<template>
  <div style="display: grid; gap: 12px; width: 240px">
    <Input aria-label="Width" default-value="240" input-mode="numeric" trailing="px" />
    <Input aria-label="Name" default-value="Kelvin" clearable />
  </div>
</template>
