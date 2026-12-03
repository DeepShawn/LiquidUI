<script setup lang="ts">
import { Menu } from "@liquidui/vue";
const rename = () => console.log("rename");
</script>

<template>
  <Menu
    aria-label="More"
    :items="[
      { label: 'Rename', onSelect: rename },
      { label: 'Duplicate' },
      'separator',
      { label: 'Delete', destructive: true },
    ]"
  />
</template>
