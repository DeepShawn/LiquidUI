<script setup lang="ts">
import { ContextMenu } from "@liquidui/vue";
const rename = () => console.log("rename");
</script>

<template>
  <ContextMenu
    aria-label="Photo"
    class="context-area"
    :items="[
      { label: 'Open' },
      { label: 'Get Info' },
      { label: 'Rename', onSelect: rename },
      'separator',
      { label: 'Duplicate' },
      { label: 'Share…', disabled: true },
      'separator',
      { label: 'Move to Trash', destructive: true },
    ]"
  >
    Right-click here
  </ContextMenu>
</template>
