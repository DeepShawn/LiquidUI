<script setup lang="ts">
import { Checkbox } from "@liquidui/vue";
</script>

<template>
  <div style="display: grid; gap: 12px">
    <label style="display: flex; align-items: center; gap: 8px">
      <Checkbox default-checked />
      Show hidden files
    </label>
    <label style="display: flex; align-items: center; gap: 8px">
      <Checkbox />
      Keep folders on top
    </label>
    <label style="display: flex; align-items: center; gap: 8px">
      <Checkbox indeterminate />
      Sync all albums
    </label>
  </div>
</template>
