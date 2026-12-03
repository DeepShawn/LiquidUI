<script setup lang="ts">
import { Button } from "@liquidui/vue";
</script>

<template>
  <div style="display: flex; gap: 12px; flex-wrap: wrap; justify-content: center">
    <Button>Normal</Button>
    <Button style="--lg-press-stretch: none">None</Button>
  </div>
</template>
